/*
 * kanban_db_connect.c — C home for upstream Slermes slermes_cli/kanban_db_connect.py.
 *
 * PoP: w16_kanbandbc_db6090_looks_like_tls_record_at @ slermes_cli/kanban_db_connect.py:_looks_like_tls_record_at
 * PoP: w16_kanbandbc_db6090_integrity_messages_ok    @ slermes_cli/kanban_db_connect.py:_integrity_messages_ok
 * PoP: w16_kanbandbc_db6090_repairable_index_names   @ slermes_cli/kanban_db_connect.py:_repairable_index_names
 *
 * Pure byte-probe / integrity-message parsers. No SQLite, filesystem, or locks.
 */
#include "slermes_json.h"
#include "slermes_py_helpers.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "noc_w16_kanbandbc_db6090.h"

static char *dupstr(const char *s) { return slermes_strdup_or_empty(s); }

/* Python (raw or "").strip() on ASCII fixtures. Returns owned copy. */
static char *py_strip(const json_t *v) {
    const char *s = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
    size_t n = strlen(s), a = 0, b = n;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    char *out = (char *)malloc(b - a + 1);
    if (!out) return dupstr("");
    memcpy(out, s + a, b - a);
    out[b - a] = '\0';
    return out;
}

json_t *w16_kanbandbc_db6090_looks_like_tls_record_at(const json_t *data, int offset) {
    int verdict = 0;
    if (data && data->type == JSON_ARRAY && offset >= 0) {
        size_t n = json_len(data);
        if (n >= (size_t)offset + 5) {
            unsigned char ctype = (unsigned char)json_get(data, (size_t)offset)->num_val;
            unsigned char major = (unsigned char)json_get(data, (size_t)offset + 1)->num_val;
            unsigned char minor = (unsigned char)json_get(data, (size_t)offset + 2)->num_val;
            unsigned int length = ((unsigned int)(unsigned char)json_get(data, (size_t)offset + 3)->num_val << 8) |
                                   (unsigned int)(unsigned char)json_get(data, (size_t)offset + 4)->num_val;
            int ok_ct = (ctype == 0x14 || ctype == 0x15 || ctype == 0x16 || ctype == 0x17);
            int ok_mn = (minor == 0x00 || minor == 0x01 || minor == 0x02 ||
                         minor == 0x03 || minor == 0x04);
            verdict = ok_ct && major == 0x03 && ok_mn && length > 0 && length <= 18432;
        }
    }
    return json_bool(verdict);
}

json_t *w16_kanbandbc_db6090_integrity_messages_ok(const json_t *messages) {
    int ok = 0;
    if (messages && messages->type == JSON_ARRAY && json_len(messages) == 1) {
        char *s = py_strip(json_get(messages, 0));
        size_t n = strlen(s);
        for (size_t i = 0; i < n; ++i) s[i] = (char)tolower((unsigned char)s[i]);
        ok = (n == 2 && s[0] == 'o' && s[1] == 'k');
        free(s);
    }
    return json_bool(ok);
}

static char *strip_cstr(const char *s) {
    size_t n = strlen(s), a = 0, b = n;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    char *out = (char *)malloc(b - a + 1);
    if (!out) return dupstr("");
    memcpy(out, s + a, b - a);
    out[b - a] = '\0';
    return out;
}

/* Match one of the two repairable patterns against an already-stripped message.
 * Returns an owned index-name copy (group("index").strip()) or NULL. */
static char *match_index_name(const char *msg) {
    static const char *p1 = "wrong # of entries in index ";
    static const char *p2 = "row ";
    static const char *p2mid = " missing from index ";
    if (!strncmp(msg, p1, strlen(p1))) {
        const char *rest = msg + strlen(p1);
        if (!*rest) return NULL;
        return strip_cstr(rest);
    }
    if (!strncmp(msg, p2, strlen(p2))) {
        const char *p = msg + strlen(p2);
        size_t digits = 0;
        while (*p >= '0' && *p <= '9') { p++; digits++; }
        if (!digits || strncmp(p, p2mid, strlen(p2mid))) return NULL;
        const char *rest = p + strlen(p2mid);
        if (!*rest) return NULL;
        return strip_cstr(rest);
    }
    return NULL;
}

json_t *w16_kanbandbc_db6090_repairable_index_names(const json_t *messages) {
    json_t *names = json_array();
    if (!messages || messages->type != JSON_ARRAY) return json_null();
    for (size_t i = 0; i < json_len(messages); ++i) {
        char *msg = py_strip(json_get(messages, i));
        if (!msg[0]) { free(msg); continue; }
        char *name = match_index_name(msg);
        free(msg);
        if (!name) { json_free(names); return json_null(); }
        int dup = 0;
        for (size_t j = 0; j < json_len(names); ++j) {
            json_t *have = json_get(names, j);
            if (have && have->type == JSON_STRING && have->str_val &&
                !strcmp(have->str_val, name)) { dup = 1; break; }
        }
        if (!dup) json_append(names, json_string(name));
        free(name);
    }
    if (json_len(names) == 0) { json_free(names); return json_null(); }
    return names;
}

/* ── Fixture-shaped connect port (batch 29) ────────────────────────── */

/* PoP: kbc29_check_file_length_json @ slermes_cli/kanban_db_connect.py:_check_file_length_invariant */
/* fx = {"journal_mode": str|null, "matches": bool|null, "pragma_raises": bool}
 * → "ok" or "exc:DatabaseError:torn-extend detected: ..." */
char *kbc29_check_file_length_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "pragma_raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("ok");
    const json_t *jv = fx ? json_obj_get(fx, "journal_mode") : NULL;
    char mode[128];
    mode[0] = '\0';
    if (jv && jv->type == JSON_STRING && jv->str_val) {
        size_t pos = 0;
        for (size_t i = 0; jv->str_val[i] && pos + 1 < sizeof(mode); i++) {
            unsigned char c = (unsigned char)jv->str_val[i];
            mode[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        mode[pos] = '\0';
    }
    if (strcmp(mode, "wal") == 0) return strdup("ok");
    const json_t *mv = fx ? json_obj_get(fx, "matches") : NULL;
    bool matches = !(mv && mv->type == JSON_BOOL && !mv->bool_val);
    /* file_length_matches_header(...) is False → raise; None/other → no raise */
    if (mv && mv->type == JSON_BOOL && !mv->bool_val)
        return strdup("exc:DatabaseError:torn-extend detected: the database file is shorter than its header page count claims");
    (void)matches;
    return strdup("ok");
}

/* ── Fixture-shaped connect ports (batch 30) ───────────────────────── */

/* PoP: kbc30_resolve_busy_timeout_json @ slermes_cli/kanban_db_connect.py:_resolve_busy_timeout_ms */
/* fx = {"env_value": str|null} — _env_int(name, 120000, minimum=1) */
char *kbc30_resolve_busy_timeout_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env_value") : NULL;
    char raw[256];
    raw[0] = '\0';
    if (ev && ev->type == JSON_STRING && ev->str_val) {
        const char *q = ev->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(raw)) len = sizeof(raw) - 1;
        memcpy(raw, q, len);
        raw[len] = '\0';
    }
    long long result = 120000;
    if (raw[0]) {
        /* int(raw) python strict */
        char *ep = NULL;
        long long x = strtoll(raw, &ep, 10);
        bool valid = ep && *ep == '\0' && ep != raw;
        if (!valid) {
            /* underscore forms */
            char clean[256];
            size_t ci = 0;
            bool bad = false;
            size_t rl = strlen(raw);
            for (size_t i = 0; i < rl; i++) {
                if (raw[i] == '_') {
                    if (i == 0 || !(raw[i-1] >= '0' && raw[i-1] <= '9') ||
                        !(i + 1 < rl && raw[i+1] >= '0' && raw[i+1] <= '9')) bad = true;
                    continue;
                }
                if (ci + 1 < sizeof(clean)) clean[ci++] = raw[i];
            }
            clean[ci] = '\0';
            if (!bad && ci > 0) {
                char *ep2 = NULL;
                long long x2 = strtoll(clean, &ep2, 10);
                if (ep2 && *ep2 == '\0' && ep2 != clean) { x = x2; valid = true; }
            }
        }
        if (valid && x >= 1) result = x;
    }
    char out[32];
    snprintf(out, sizeof(out), "%lld", result);
    return strdup(out);
}

static bool kbc30_tls_at(const unsigned char *d, size_t len, size_t off) {
    if (len < off + 5) return false;
    unsigned int ct = d[off], major = d[off+1], minor = d[off+2];
    unsigned int length = ((unsigned int)d[off+3] << 8) | d[off+4];
    return (ct == 0x14 || ct == 0x15 || ct == 0x16 || ct == 0x17) &&
           major == 0x03 && minor <= 0x04 && length > 0 && length <= 18432;
}

/* PoP: kbc30_validate_sqlite_header_json @ slermes_cli/kanban_db_connect.py:_validate_sqlite_header */
/* fx = {"kind": "missing|empty|content", "head_hex": str} → "ok" or exc render */
char *kbc30_validate_sqlite_header_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "kind") : NULL;
    const char *kind = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    if (strcmp(kind, "missing") == 0 || strcmp(kind, "empty") == 0)
        return strdup("ok");
    const json_t *hv = fx ? json_obj_get(fx, "head_hex") : NULL;
    const char *hx = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    size_t hl = strlen(hx) / 2;
    unsigned char head[64];
    size_t hn = hl < sizeof(head) ? hl : sizeof(head);
    for (size_t i = 0; i < hn; i++) {
        char seg[3] = {hx[i*2], hx[i*2+1], 0};
        head[i] = (unsigned char)strtol(seg, NULL, 16);
    }
    static const char SQLITE_HEADER[] = "SQLite format 3";
    if (hn >= 16 && memcmp(head, SQLITE_HEADER, 16) == 0)
        return strdup("ok");
    const char *signature = "";
    char sigbuf[64];
    if (hn >= 5 && memcmp(head, "SQLit", 5) == 0 && kbc30_tls_at(head, hn, 5)) {
        snprintf(sigbuf, sizeof(sigbuf), " (TLS record header detected at byte offset 5)");
        signature = sigbuf;
    } else if (kbc30_tls_at(head, hn, 0)) {
        snprintf(sigbuf, sizeof(sigbuf), " (TLS record header detected at byte offset 0)");
        signature = sigbuf;
    }
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    char hex32[128];
    size_t hn32 = hn < 32 ? hn : 32;
    size_t pos = 0;
    for (size_t i = 0; i < hn32; i++) {
        if (i) hex32[pos++] = ' ';
        pos += (size_t)snprintf(hex32 + pos, sizeof(hex32) - pos, "%02x", head[i]);
    }
    hex32[pos] = '\0';
    char *out = NULL;
    asprintf(&out, "exc:DatabaseError:file is not a database: invalid SQLite header for %s%s; first_32=%s",
             path, signature, hex32);
    return out;
}

/* ---- batch72: sqlite busy-error classification ---- */

/* PoP: kb72_is_busy_error_json @ slermes_cli/kanban_db_connect.py:_is_busy_error
 * fx = {is_operational:bool, message:str} */
char *kb72_is_busy_error_json(const json_t *fx) {
    const json_t *ov = fx ? json_obj_get(fx, "is_operational") : NULL;
    if (!ov || ov->type != JSON_BOOL || !ov->bool_val) return strdup("False");
    const json_t *mv = json_obj_get(fx, "message");
    const char *msg = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char low[1024];
    size_t p = 0;
    for (size_t i = 0; msg[i] && p + 1 < sizeof low; i++) {
        char c = msg[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        low[p++] = c;
    }
    low[p] = 0;
    if (strstr(low, "database is locked") || strstr(low, "database is busy")) {
        return strdup("True");
    }
    return strdup("False");
}
