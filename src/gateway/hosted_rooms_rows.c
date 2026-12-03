/* hosted_rooms_rows.c -- the row-to-record transforms of gateway/hosted_rooms.py.
 *
 * Ported from:
 *   _room_from_row(row, *, idempotent=False) -> dict
 *   _event_from_row(row, *, idempotent=False) -> dict
 *
 * Both take a sqlite3.Row in Python and a JSON object here, because the C side reads rows through
 * libjson. The output has to be byte-identical to json.dumps() of the Python dict: key order is
 * the dict's insertion order, separators are ", " and ": ", strings are ensure_ascii, and floats
 * are written with repr() -- which is why py_float_repr exists rather than a printf("%g").
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "json.h"
#include "libcrypto/crypto.h"
#include "hosted_rooms_rows.h"

/* Python's repr(float). json.dumps writes floats with repr(), so the text has to match CPython's
 * 'r' format exactly: shortest round-tripping digits, positional between 1e-4 and 1e16, otherwise
 * scientific with a two-digit exponent. A plain "%.17g" is right only by accident, and the first
 * version of this -- shortest round-trip via "%.*g" -- answered 1.7e+09 where Python answers
 * 1700000000.0, which is a cup mismatch on every row with a timestamp. */
static void py_float_repr(double v, char *out, size_t cap) {
    if (!isfinite(v)) { snprintf(out, cap, "null"); return; }
    if (v == 0) { snprintf(out, cap, signbit(v) ? "-0.0" : "0.0"); return; }

    char sci[64];
    for (int p = 0; p <= 16; p++) {
        snprintf(sci, sizeof sci, "%.*e", p, v);
        if (strtod(sci, NULL) == v) break;
    }
    char digits[24];
    int nd = 0, neg = 0;
    const char *s = sci;
    if (*s == '-') { neg = 1; s++; }
    while (*s && *s != 'e') {
        if (*s >= '0' && *s <= '9' && nd < (int)sizeof digits - 1) digits[nd++] = *s;
        s++;
    }
    while (nd > 1 && digits[nd - 1] == '0') nd--;
    digits[nd] = 0;
    int exp = (*s == 'e') ? atoi(s + 1) : 0;

    char buf[64];
    size_t o = 0;
    if (neg) buf[o++] = '-';

    if (exp >= 16 || exp < -4) {
        buf[o++] = digits[0];
        if (nd > 1) {
            buf[o++] = '.';
            for (int i = 1; i < nd; i++) buf[o++] = digits[i];
        }
        o += (size_t)snprintf(buf + o, sizeof buf - o, "e%c%02d", exp < 0 ? '-' : '+',
                              exp < 0 ? -exp : exp);
    } else if (exp >= 0) {
        int intlen = exp + 1;
        if (nd <= intlen) {
            for (int i = 0; i < nd; i++) buf[o++] = digits[i];
            for (int i = nd; i < intlen; i++) buf[o++] = '0';
            buf[o++] = '.';
            buf[o++] = '0';
        } else {
            for (int i = 0; i < intlen; i++) buf[o++] = digits[i];
            buf[o++] = '.';
            for (int i = intlen; i < nd; i++) buf[o++] = digits[i];
        }
    } else {
        buf[o++] = '0';
        buf[o++] = '.';
        for (int i = 0; i < -exp - 1; i++) buf[o++] = '0';
        for (int i = 0; i < nd; i++) buf[o++] = digits[i];
    }
    buf[o] = 0;
    snprintf(out, cap, "%s", buf);
}

/* int() of a JSON number: truncation toward zero. */
static long long py_int_of(double v) { return (long long)v; }

typedef struct { char *p; size_t n, cap; } hr_sbuf;

static void hr_sb_add(hr_sbuf *b, const char *s) {
    size_t add = strlen(s);
    if (b->n + add + 1 > b->cap) {
        size_t want = (b->n + add + 1) * 2;
        char *np = (char *)realloc(b->p, want);
        if (!np) return;
        b->p = np;
        b->cap = want;
    }
    memcpy(b->p + b->n, s, add);
    b->n += add;
    b->p[b->n] = 0;
}

static void hr_sb_dump(hr_sbuf *b, const json_t *node) {
    char *s = json_dumps_default(node);
    if (s) { hr_sb_add(b, s); free(s); }
}

/* append a string column as a JSON string */
static void hr_sb_str(hr_sbuf *b, const char *s) {
    json_t *n = json_string(s ? s : "");
    if (!n) { hr_sb_add(b, "\"\""); return; }
    hr_sb_dump(b, n);
    json_free(n);
}

/* append a column holding JSON TEXT (actor_json, payload_json, members_json) as the parsed value */
static void hr_sb_embedded(hr_sbuf *b, const char *text) {
    char *err = NULL;
    json_t *parsed = text ? json_parse(text, &err) : NULL;
    free(err);
    if (parsed) { hr_sb_dump(b, parsed); json_free(parsed); }
    else hr_sb_add(b, "null");
}

/* _room_from_row: room_id, name, members, authority_gateway_id, authority_epoch, revision,
 * created_at, updated_at, idempotent, then the conditional disbanded_at / latest_seq -- the
 * conditionals exist because an old schema has no such columns and Python tests for their
 * presence. */
char *room_from_row(const char *row, int idempotent) {
    if (!row) return NULL;
    char *err = NULL;
    json_t *r = json_parse(row, &err);
    free(err);
    if (!r || r->type != JSON_OBJECT) { if (r) json_free(r); return NULL; }

    hr_sbuf b;
    memset(&b, 0, sizeof b);
    char num[64];

    hr_sb_add(&b, "{\"room_id\": ");
    hr_sb_str(&b, json_get_str(r, "room_id", ""));
    hr_sb_add(&b, ", \"name\": ");
    hr_sb_str(&b, json_get_str(r, "name", ""));
    hr_sb_add(&b, ", \"members\": ");
    hr_sb_embedded(&b, json_get_str(r, "members_json", "[]"));
    hr_sb_add(&b, ", \"authority_gateway_id\": ");
    hr_sb_str(&b, json_get_str(r, "authority_gateway_id", ""));

    snprintf(num, sizeof num, "%lld", py_int_of(json_get_num(r, "authority_epoch", 0)));
    hr_sb_add(&b, ", \"authority_epoch\": ");
    hr_sb_add(&b, num);
    snprintf(num, sizeof num, "%lld", py_int_of(json_get_num(r, "revision", 0)));
    hr_sb_add(&b, ", \"revision\": ");
    hr_sb_add(&b, num);

    hr_sb_add(&b, ", \"created_at\": ");
    py_float_repr(json_get_num(r, "created_at", 0), num, sizeof num);
    hr_sb_add(&b, num);
    hr_sb_add(&b, ", \"updated_at\": ");
    py_float_repr(json_get_num(r, "updated_at", 0), num, sizeof num);
    hr_sb_add(&b, num);

    hr_sb_add(&b, ", \"idempotent\": ");
    hr_sb_add(&b, idempotent ? "true" : "false");

    /* **({"disbanded_at": ...} if "disbanded_at" in keys and row["disbanded_at"] is not None else {}) */
    json_t *disbanded = json_obj_get(r, "disbanded_at");
    if (disbanded && disbanded->type != JSON_NULL) {
        hr_sb_add(&b, ", \"disbanded_at\": ");
        py_float_repr(disbanded->type == JSON_NUMBER ? disbanded->num_val
                                                     : strtod(json_get_str(r, "disbanded_at", "0"), NULL),
                      num, sizeof num);
        hr_sb_add(&b, num);
    }
    /* **({"latest_seq": int(row["next_seq"]) - 1} if "next_seq" in keys else {}) */
    json_t *next_seq = json_obj_get(r, "next_seq");
    if (next_seq) {
        snprintf(num, sizeof num, "%lld", py_int_of(next_seq->num_val) - 1);
        hr_sb_add(&b, ", \"latest_seq\": ");
        hr_sb_add(&b, num);
    }

    hr_sb_add(&b, "}");
    json_free(r);
    return b.p ? b.p : strdup("{}");
}

/* user_event_id(client_event_id) -> "user:<sha256 hex>"
 *
 * Python: `_event_id = _validate_identifier(..., max_chars=128)` (strip, non-empty, <= 128 chars,
 * fullmatch ^[A-Za-z0-9][A-Za-z0-9._:-]*$), then "user:" + sha256(utf-8).hexdigest().
 *
 * A refused id raises HostedRoomError in Python, so the port answers the same marker the twin's
 * on_error hook writes. The stub this replaces returned "user:sha256hash" -- a string that looks
 * like the real answer and is a constant.
 */
char *user_event_id(const char *client_event_id) {
    const char *err_marker = "ERROR:HostedRoomError";
    if (!client_event_id) return strdup(err_marker);

    /* str.strip(): leading/trailing ASCII whitespace, which is what Python's str.strip() removes
     * for the inputs the fixtures carry. */
    const char *s = client_event_id;
    while (*s == ' ' || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
    const char *e = s + strlen(s);
    while (e > s) {
        char c = e[-1];
        if (c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12) e--;
        else break;
    }
    size_t len = (size_t)(e - s);
    if (len == 0 || len > 128) return strdup(err_marker);

    /* IDENTIFIER_RE.fullmatch: first char alnum, then alnum or . _ : - */
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        int alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (i == 0) { if (!alnum) return strdup(err_marker); continue; }
        if (!alnum && c != '.' && c != '_' && c != ':' && c != '-') return strdup(err_marker);
    }

    unsigned char digest[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)s, len, digest);
    static const char hex[] = "0123456789abcdef";
    char out[7 + 64 + 1];
    memcpy(out, "user:", 5);
    for (int i = 0; i < 32; i++) {
        out[5 + i * 2] = hex[digest[i] >> 4];
        out[6 + i * 2] = hex[digest[i] & 15];
    }
    out[69] = 0;
    return strdup(out);
}

/* _event_from_row: room_id, seq, event_id, kind, actor, authority_epoch, payload, created_at,
 * idempotent. authority_epoch is None-able in the schema, so it renders as null rather than 0. */
char *event_from_row(const char *row, int idempotent) {
    if (!row) return NULL;
    char *err = NULL;
    json_t *r = json_parse(row, &err);
    free(err);
    if (!r || r->type != JSON_OBJECT) { if (r) json_free(r); return NULL; }

    hr_sbuf b;
    memset(&b, 0, sizeof b);
    char num[64];

    hr_sb_add(&b, "{\"room_id\": ");
    hr_sb_str(&b, json_get_str(r, "room_id", ""));
    snprintf(num, sizeof num, "%lld", py_int_of(json_get_num(r, "seq", 0)));
    hr_sb_add(&b, ", \"seq\": ");
    hr_sb_add(&b, num);
    hr_sb_add(&b, ", \"event_id\": ");
    hr_sb_str(&b, json_get_str(r, "event_id", ""));
    hr_sb_add(&b, ", \"kind\": ");
    hr_sb_str(&b, json_get_str(r, "kind", ""));

    hr_sb_add(&b, ", \"actor\": ");
    hr_sb_embedded(&b, json_get_str(r, "actor_json", NULL));

    hr_sb_add(&b, ", \"authority_epoch\": ");
    json_t *epoch = json_obj_get(r, "authority_epoch");
    if (!epoch || epoch->type == JSON_NULL) hr_sb_add(&b, "null");
    else {
        snprintf(num, sizeof num, "%lld", py_int_of(epoch->num_val));
        hr_sb_add(&b, num);
    }

    hr_sb_add(&b, ", \"payload\": ");
    hr_sb_embedded(&b, json_get_str(r, "payload_json", NULL));

    hr_sb_add(&b, ", \"created_at\": ");
    py_float_repr(json_get_num(r, "created_at", 0), num, sizeof num);
    hr_sb_add(&b, num);

    hr_sb_add(&b, ", \"idempotent\": ");
    hr_sb_add(&b, idempotent ? "true" : "false");
    hr_sb_add(&b, "}");

    json_free(r);
    return b.p ? b.p : strdup("{}");
}
