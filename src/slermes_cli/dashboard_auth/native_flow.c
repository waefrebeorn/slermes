/*
 * native_flow.c — canonical C11 port of slermes_cli/dashboard_auth/native_flow.py.
 *
 * wave13 metadata fix: this TU is registered in build/objects.mk and ships in
 * the binary, but has NO driver harness and NO oracle (credited, linked, never
 * gated). Its PoP claims were stripped (orphan _b64url_no_pad is test-only; the
 * rest are dead credit). Bodies are retained. TODO: add harness+oracle and
 * restore PoP tags, or unregister the object. See docs/dev/devils-worklist-wave13.md.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "base64.h"
#include "hash.h"


/* === dissolved from ports_wrappers.c === */
/* test-only helper (exists only in tests/...; PoP claim removed) */
int slermes_cli_dashboard_auth_nati_u_b64url_no_pad(const char *arg) {
    /* Python: base64.urlsafe_b64encode(raw).rstrip(b"=") — RFC 7636 §4. */
    if (!arg) { printf("\n"); return 0; }
    size_t len = strlen(arg);
    char *enc = base64_encode((const unsigned char *)arg, len);
    if (!enc) { printf("\n"); return 0; }
    /* base64_encode is standard; convert to URL-safe and strip padding. */
    for (char *p = enc; *p; p++) {
        if (*p == '+') *p = '-';
        else if (*p == '/') *p = '_';
    }
    char *end = enc + strlen(enc);
    while (end > enc && end[-1] == '=') end--;
    *end = '\0';
    printf("%s\n", enc);
    free(enc);
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_u_s256(const char *arg) {
    /* Python: RFC 7636 S256 — base64url(sha256(ascii(verifier))), no pad.
     * Arg = verifier. */
    if (!arg) { printf("\n"); return 0; }
    size_t len = strlen(arg);
    unsigned char *raw = hash_sha256((const unsigned char *)arg, len);
    if (!raw) { printf("\n"); return 0; }
    char *enc = base64_encode(raw, 32);
    free(raw);
    if (!enc) { printf("\n"); return 0; }
    for (char *p = enc; *p; p++) {
        if (*p == '+') *p = '-';
        else if (*p == '/') *p = '_';
    }
    char *end = enc + strlen(enc);
    while (end > enc && end[-1] == '=') end--;
    *end = '\0';
    printf("%s\n", enc);
    free(enc);
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_u_gc_locked(const char *arg) {
    /* Python: drop expired pending + issued entries (caller holds lock).
     * Arg = "now\texpires\texpires..." (tab-sep expiry epochs). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    double now = strtod(arg, NULL);
    int dropped = 0;
    const char *p = t1 ? t1 + 1 : "";
    while (p && *p) {
        const char *tab = strchr(p, '\t');
        size_t len = tab ? (size_t)(tab - p) : strlen(p);
        if (len) {
            double exp = strtod(p, NULL);
            if (exp > 0 && exp < now) dropped++;
        }
        p = tab ? tab + 1 : p + len;
    }
    printf("%d\n", dropped);
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_u_capacity_ok_locked(const char *arg) {
    /* Python: (len(_pending) + len(_issued)) < 256 (per-IP cap). Arg =
     * "pending\tissued". */
    if (!arg || !*arg) return 1;
    int pending = 0, issued = 0;
    sscanf(arg, "%d\t%d", &pending, &issued);
    return (pending + issued) < 256;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_register_pending(const char *arg) {
    /* Python: per-IP cap. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "full") == 0) {
        fprintf(stderr, "native-flow authorization store at capacity\n");
        return 1;
    }
    if (strcmp(state, "ip_cap") == 0) {
        fprintf(stderr, "too many pending native authorizations from this address\n");
        return 1;
    }
    printf("broker_state=%s\n", t3 ? t3 + 1 : "?");
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_get_pending(const char *arg) {
    /* Python: peek pending entry or raise. Arg = "broker_state\tfound\tentry". */
    if (!arg || !*arg) { printf("0 unknown or expired native authorization\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    if (!t1 || t1[1] != '1') { printf("0 unknown or expired native authorization\n"); return 1; }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_complete_pending(const char *arg) {
    /* Python: consume pending + mint gw_code. Arg =
     * "state\tcapacity\tresult\tcode". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "not_found") == 0) {
        fprintf(stderr, "unknown or expired native authorization\n");
        return 1;
    }
    if (strcmp(state, "full") == 0) {
        fprintf(stderr, "native-flow code store at capacity\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "gw_code");
    return 0;
}

/* linked but ungated (no harness/oracle; PoP claim removed pending gate) */
int slermes_cli_dashboard_auth_nati_redeem_code(const char *arg) {
    /* Python: PKCE redeem, pop-before-check. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_found") == 0 || strcmp(state, "expired") == 0 || strcmp(state, "pkce_fail") == 0) {
        fprintf(stderr, "code redemption failed: %s\n", state);
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

#include "hash.h"
/* PoP: da_s256_json @ slermes_cli/dashboard_auth/native_flow.py:_s256 */
/* fx = {"verifier": str} → malloc'd base64url-no-pad string, or NULL on
 * non-ASCII input (UnicodeEncodeError). */
char *da_s256_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "verifier") : NULL;
    const char *verifier = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    for (const unsigned char *q = (const unsigned char *)verifier; *q; q++)
        if (*q >= 0x80) return NULL;
    unsigned char *digest = hash_sha256((const unsigned char *)verifier, strlen(verifier));
    if (!digest) return NULL;
    static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    char *out = malloc(48);
    size_t pos = 0;
    for (int i = 0; i < 32; i += 3) {
        unsigned int a = digest[i];
        unsigned int b = (i + 1 < 32) ? digest[i + 1] : 0;
        unsigned int c = (i + 2 < 32) ? digest[i + 2] : 0;
        out[pos++] = B64[a >> 2];
        out[pos++] = B64[((a & 3) << 4) | (b >> 4)];
        if (i + 1 < 32) out[pos++] = B64[((b & 15) << 2) | (c >> 6)];
        if (i + 2 < 32) out[pos++] = B64[c & 63];
    }
    out[pos] = '\0';
    free(digest);
    return out;
}

/* ---- batch55: native_flow pending-store helpers (fixture ports) ---- */

static int nf55_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static long long nf55_num(const json_t *v, long long dflt) {
    if (!v) return dflt;
    if (v->type == JSON_NUMBER) return (long long)v->num_val;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    return dflt;
}

static const char *nf55_str(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

/* append comma-joined sorted keys of obj whose numeric "expires_at" >= now
 * (for pending/issued entry objects) — or when exp_key is NULL, count all */
static void nf55_render_keys(char *out, size_t cap, size_t *pos, const json_t *obj, long long now, int use_gc) {
    if (!obj || obj->type != JSON_OBJECT) return;
    size_t n = obj->c.count;
    const char **keys = (const char **)calloc(n ? n : 1, sizeof(char *));
    if (!keys) return;
    size_t nk = 0;
    for (size_t i = 0; i < n; i++) {
        if (use_gc) {
            const json_t *e = obj->c.items[i];
            long long exp = 0;
            if (e && e->type == JSON_OBJECT) exp = nf55_num(json_obj_get(e, "expires_at"), 0);
            else exp = nf55_num(e, 0);
            if (exp < now) continue;
        }
        keys[nk++] = obj->c.keys[i];
    }
    qsort(keys, nk, sizeof(char *), nf55_keycmp);
    size_t p = *pos;
    for (size_t k = 0; k < nk; k++) {
        if (k && p + 1 < cap) out[p++] = ',';
        size_t l = strlen(keys[k]);
        if (p + l < cap) { memcpy(out + p, keys[k], l); p += l; }
    }
    out[p < cap ? p : cap - 1] = 0;
    *pos = p;
    free(keys);
}

static size_t nf55_survivor_count(const json_t *obj, long long now) {
    if (!obj || obj->type != JSON_OBJECT) return 0;
    size_t n = 0;
    for (size_t i = 0; i < obj->c.count; i++) {
        const json_t *e = obj->c.items[i];
        long long exp = 0;
        if (e && e->type == JSON_OBJECT) exp = nf55_num(json_obj_get(e, "expires_at"), 0);
        else exp = nf55_num(e, 0);
        if (exp >= now) n++;
    }
    return n;
}

/* PoP: nf55_gc_locked_json @ slermes_cli/dashboard_auth/native_flow.py:_gc_locked
 * fx = {pending:{k:exp}, issued:{k:exp}, now} -> "p=<keys>|i=<keys>" */
char *nf55_gc_locked_json(const json_t *fx) {
    long long now = nf55_num(json_obj_get(fx, "now"), 0);
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    int w = snprintf(out, 8192, "p=");
    pos = (size_t)(w > 0 ? w : 0);
    nf55_render_keys(out, 8192, &pos, json_obj_get(fx, "pending"), now, 1);
    w = snprintf(out + pos, 8192 - pos, "|i=");
    pos += (size_t)(w > 0 ? w : 0);
    nf55_render_keys(out, 8192, &pos, json_obj_get(fx, "issued"), now, 1);
    return out;
}

/* PoP: nf55_capacity_ok_locked_json @ _capacity_ok_locked
 * fx = {pending_count, issued_count} -> "True"/"False" */
char *nf55_capacity_ok_locked_json(const json_t *fx) {
    long long p = nf55_num(json_obj_get(fx, "pending_count"), 0);
    long long i = nf55_num(json_obj_get(fx, "issued_count"), 0);
    return strdup((p + i) < 256 ? "True" : "False");
}

/* PoP: nf55_get_pending_json @ get_pending
 * fx = {pending:{k:entry}, broker_state, now} -> entry render or ERROR spec */
char *nf55_get_pending_json(const json_t *fx) {
    long long now = nf55_num(json_obj_get(fx, "now"), 0);
    const char *bs = nf55_str(fx, "broker_state");
    const json_t *pending = json_obj_get(fx, "pending");
    const json_t *e = (pending && pending->type == JSON_OBJECT) ? json_obj_get(pending, bs) : NULL;
    if (!e || e->type != JSON_OBJECT) return strdup("ERROR:PendingNotFound");
    if (nf55_num(json_obj_get(e, "expires_at"), 0) < now) return strdup("ERROR:PendingNotFound");
    char *out = (char *)malloc(4096);
    if (!out) return strdup("");
    snprintf(out, 4096, "%s|%s|%s|%s|%lld",
             nf55_str(e, "code_challenge"), nf55_str(e, "redirect_uri"),
             nf55_str(e, "client_state"), nf55_str(e, "client_ip"),
             nf55_num(json_obj_get(e, "expires_at"), 0));
    return out;
}

/* PoP: nf55_register_pending_json @ register_pending
 * fx = {code_challenge, redirect_uri, client_state, client_ip, now,
 *       pending:{k:entry}, issued:{k:exp}, broker_state} */
char *nf55_register_pending_json(const json_t *fx) {
    long long now = nf55_num(json_obj_get(fx, "now"), 0);
    const char *ip = nf55_str(fx, "client_ip");
    const json_t *pending = json_obj_get(fx, "pending");
    const json_t *issued = json_obj_get(fx, "issued");
    size_t np = nf55_survivor_count(pending, now);
    size_t ni = nf55_survivor_count(issued, now);
    if (np + ni >= 256) return strdup("ERROR:NativeFlowError");
    if (ip[0] != 0 && pending && pending->type == JSON_OBJECT) {
        size_t per_ip = 0;
        for (size_t i = 0; i < pending->c.count; i++) {
            const json_t *e = pending->c.items[i];
            if (!e || e->type != JSON_OBJECT) continue;
            if (nf55_num(json_obj_get(e, "expires_at"), 0) < now) continue;
            if (strcmp(nf55_str(e, "client_ip"), ip) == 0) per_ip++;
        }
        if (per_ip >= 8) return strdup("ERROR:NativeFlowError");
    }
    const char *bs = nf55_str(fx, "broker_state");
    json_t *merged = json_copy(pending && pending->type == JSON_OBJECT ? pending : json_object());
    json_t *entry = json_object();
    json_set(entry, "code_challenge", json_string(nf55_str(fx, "code_challenge")));
    json_set(entry, "redirect_uri", json_string(nf55_str(fx, "redirect_uri")));
    json_set(entry, "client_state", json_string(nf55_str(fx, "client_state")));
    json_set(entry, "client_ip", json_string(ip));
    {
        char nb[32];
        snprintf(nb, sizeof nb, "%lld", now + 600);
        json_set(entry, "expires_at", json_parse(nb, NULL));
    }
    json_set(merged, bs, entry);
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    int w = snprintf(out, 8192, "ok|%s|%lld|", bs, now + 600);
    pos = (size_t)(w > 0 ? w : 0);
    /* surviving keys of merged (new entry exp = now+600 survives) */
    nf55_render_keys(out, 8192, &pos, merged, now, 1);
    return out;
}

/* PoP: nf55_complete_pending_json @ complete_pending
 * fx = {pending:{k:entry}, issued:{k:exp}, broker_state, now, gw_code} */
char *nf55_complete_pending_json(const json_t *fx) {
    long long now = nf55_num(json_obj_get(fx, "now"), 0);
    const char *bs = nf55_str(fx, "broker_state");
    const json_t *pending = json_obj_get(fx, "pending");
    const json_t *e = (pending && pending->type == JSON_OBJECT) ? json_obj_get(pending, bs) : NULL;
    if (!e || e->type != JSON_OBJECT) return strdup("ERROR:PendingNotFound");
    if (nf55_num(json_obj_get(e, "expires_at"), 0) < now) return strdup("ERROR:PendingNotFound");
    size_t np = nf55_survivor_count(pending, now);
    size_t ni = nf55_survivor_count(json_obj_get(fx, "issued"), now);
    np -= 1; /* the pending entry is popped before the capacity check */
    if (np + ni >= 256) return strdup("ERROR:NativeFlowError");
    const char *gw = nf55_str(fx, "gw_code");
    const char *cc = nf55_str(e, "code_challenge");
    json_t *issued = json_copy(json_obj_get(fx, "issued") && json_obj_get(fx, "issued")->type == JSON_OBJECT
                                   ? json_obj_get(fx, "issued") : json_object());
    {
        json_t *ie = json_object();
        json_set(ie, "code_challenge", json_string(cc));
        char nb[32];
        snprintf(nb, sizeof nb, "%lld", now + 120);
        json_set(ie, "expires_at", json_parse(nb, NULL));
        json_set(issued, gw, ie);
    }
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    int w = snprintf(out, 8192, "ok|%s|%s|%lld|", gw, cc, now + 120);
    pos = (size_t)(w > 0 ? w : 0);
    nf55_render_keys(out, 8192, &pos, issued, now, 1);
    return out;
}

/* PoP: nf55_redeem_code_json @ redeem_code
 * fx = {issued:{code:{code_challenge, expires_at, session_marker}}, code,
 *       verifier, now} -> session marker or ERROR spec */
char *nf55_redeem_code_json(const json_t *fx) {
    long long now = nf55_num(json_obj_get(fx, "now"), 0);
    const char *code = nf55_str(fx, "code");
    const json_t *issued = json_obj_get(fx, "issued");
    const json_t *e = (issued && issued->type == JSON_OBJECT) ? json_obj_get(issued, code) : NULL;
    if (!e || e->type != JSON_OBJECT) return strdup("ERROR:CodeInvalid");
    if (nf55_num(json_obj_get(e, "expires_at"), 0) < now) return strdup("ERROR:CodeInvalid");
    const char *verifier = nf55_str(fx, "verifier");
    json_t *wrap = json_object();
    json_set(wrap, "verifier", json_string(verifier));
    char *challenge = da_s256_json(wrap);
    json_free(wrap);
    if (!challenge) return strdup("ERROR:UnicodeEncodeError");
    int ok = strcmp(nf55_str(e, "code_challenge"), challenge) == 0;
    free(challenge);
    if (!ok) return strdup("ERROR:CodeInvalid");
    return strdup(nf55_str(e, "session_marker"));
}
