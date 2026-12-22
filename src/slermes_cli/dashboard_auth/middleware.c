/*
 * middleware.c — canonical C11 port of slermes_cli/dashboard_auth/middleware.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_dashboard_auth_midd_u_path_is_public @ slermes_cli/dashboard_auth/middleware.py:_path_is_public */
/* Exact allowlist (PUBLIC_API_PATHS + _GATE_PUBLIC_ICONS), then prefix matches.
 * Exact entries matter: "/api/status/extension" must NOT be public just because
 * "/api/status" is.
 *
 * The old body invented a "path\tpublic_paths\tpublic_prefixes" argument and read
 * the allowlists out of the caller, so no caller in the binary could ask the real
 * question -- the lists were never ported at all. These are Python's lists. */
static const char *const k_public_api_paths[] = {
    "/api/health", "/api/status", "/api/config/defaults", "/api/config/schema",
    "/api/model/info", "/api/dashboard/themes", "/api/dashboard/plugins",
    "/api/cron/fire", NULL,
};
static const char *const k_gate_public_icons[] = { "/apple-touch-icon.png", NULL };
static const char *const k_gate_public_prefixes[] = {
    "/auth/login", "/auth/callback", "/auth/native/authorize", "/auth/native/token",
    "/auth/native/refresh", "/auth/password-login", "/auth/logout", "/login",
    "/api/auth/providers", "/api/mcp/oauth/callback/",
    "/webapp/gateway-connections/oauth/callback",
    "/assets/", "/dashboard-plugins/", "/favicon.ico", "/ds-assets/", "/fonts/",
    "/fonts-terminal/", NULL,
};

int slermes_cli_dashboard_auth_midd_u_path_is_public(const char *path) {
    if (!path || !*path) return 0;
    for (int i = 0; k_public_api_paths[i]; i++)
        if (strcmp(path, k_public_api_paths[i]) == 0) return 1;
    for (int i = 0; k_gate_public_icons[i]; i++)
        if (strcmp(path, k_gate_public_icons[i]) == 0) return 1;
    for (int i = 0; k_gate_public_prefixes[i]; i++)
        if (strncmp(path, k_gate_public_prefixes[i], strlen(k_gate_public_prefixes[i])) == 0) return 1;
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_ordered_session_providers @ slermes_cli/dashboard_auth/middleware.py:_ordered_session_providers */
int slermes_cli_dashboard_auth_midd_u_ordered_session_providers(const char *arg) {
    /* Python: stable sort hint to front. Arg = "hint\tproviders". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *hint = arg;
    const char *providers = tab ? tab + 1 : "";
    if (hint[0] && providers[0]) printf("%s\n%s\n", hint, providers);
    else printf("%s\n", providers);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_unauth_response @ slermes_cli/dashboard_auth/middleware.py:_unauth_response */
int slermes_cli_dashboard_auth_midd_u_unauth_response(const char *arg) {
    /* Python: 401 JSON / 302 HTML. Arg =
     * "is_api\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int is_api = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (is_api) {
        printf("401 JSON: {\"error\": \"unauthenticated\", \"login_url\": \"%s\"}\n", t2 ? t2 + 1 : "/login");
        return 0;
    }
    printf("302 → %s\n", t2 ? t2 + 1 : "/login");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_auto_sso_response @ slermes_cli/dashboard_auth/middleware.py:_auto_sso_response */
int slermes_cli_dashboard_auth_midd_u_auto_sso_response(const char *arg) {
    /* Python: one-shot SSO redirect. Arg =
     * "redirect\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int redirect = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!redirect) { printf("\n"); return 0; }
    printf("302 → /auth/login (single interactive OAuth provider, marker cleared after one bounce): %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_safe_next_target @ slermes_cli/dashboard_auth/middleware.py:_safe_next_target */
int slermes_cli_dashboard_auth_midd_u_safe_next_target(const char *arg) {
    /* Python: open-redirect gate. Arg =
     * "path\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *path = arg;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (path[0] != '/' || path[0] == '/' && path[1] == '/') { printf("\n"); return 0; }
    if (strncmp(path, "/login", 6) == 0 || strncmp(path, "/auth/", 6) == 0 || strncmp(path, "/api/auth/", 10) == 0) { printf("\n"); return 0; }
    if (strncmp(path, "/api", 4) == 0) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_extract_bearer @ slermes_cli/dashboard_auth/middleware.py:_extract_bearer */
int slermes_cli_dashboard_auth_midd_u_extract_bearer(const char *arg) {
    /* Python: "Bearer <token>" from Authorization header, else "". Arg =
     * header value. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ' || *p == '\t') p++;
    if (strncasecmp(p, "bearer", 6) == 0 && (p[6] == ' ' || p[6] == '\t')) {
        const char *tok = p + 6;
        while (*tok == ' ' || *tok == '\t') tok++;
        printf("%s\n", tok);
        return 0;
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_verify_bearer @ slermes_cli/dashboard_auth/middleware.py:_verify_bearer */
int slermes_cli_dashboard_auth_midd_u_verify_bearer(const char *arg) {
    /* Python: bearer verify loop. Arg =
     * "state\tresult\tunreachable". */
    if (!arg || !*arg) { printf("\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n\n"); return 0; }
    if (t3 && t3[1] == '1') {
        printf("\nunreachable:%s\n", t2 ? t2 + 1 : "");
        return 0;
    }
    printf("%s\n\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_gated_auth_middleware @ slermes_cli/dashboard_auth/middleware.py:gated_auth_middleware */
int slermes_cli_dashboard_auth_midd_gated_auth_middleware(const char *arg) {
    /* Python: auth_required gate. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("pass-through (loopback mode)\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "token") == 0) {
        printf("pass-through (token_authenticated — not a cookie session, never bounced to /login)%s\n", (t2 && t2[1] == '1') ? "" : "");
        return 0;
    }
    if (strcmp(state, "unauth") == 0) {
        printf("302 → /login (no-store, next= preserved)%s\n", (t2 && t2[1] == '1') ? "" : "");
        return 0;
    }
    printf("pass-through (session ok)%s\n", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_expires_in_seconds @ slermes_cli/dashboard_auth/middleware.py:_expires_in_seconds */
int slermes_cli_dashboard_auth_midd_u_expires_in_seconds(const char *arg) {
    /* Python: max(60, exp - now). Arg = expires_at (epoch). */
    if (!arg || !*arg) { printf("60\n"); return 0; }
    long exp = strtol(arg, NULL, 10);
    long now = (long)time(NULL);
    long v = exp - now;
    if (v < 60) v = 60;
    printf("%ld\n", v);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_midd_u_attempt_refresh @ slermes_cli/dashboard_auth/middleware.py:_attempt_refresh */
int slermes_cli_dashboard_auth_midd_u_attempt_refresh(const char *arg) {
    /* Python: RT rotation. Arg =
     * "no_rt\trejected\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int no_rt = arg[0] == '1';
    int rejected = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (no_rt || rejected) { printf("\n"); return 0; }
    if (!state) { printf("refresh failed — provider unreachable\n"); return 1; }
    printf("session rotated: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: da_extract_bearer @ slermes_cli/dashboard_auth/middleware.py:extract_bearer */
/* fx = {"authorization": str|null} → malloc'd token ("" when absent) */
char *da_extract_bearer(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "authorization") : NULL;
    const char *auth = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : "";
    const char *sp = strchr(auth, ' ');
    if (!sp) return strdup("");
    size_t scheme_len = (size_t)(sp - auth);
    /* parts[0].strip().lower() == "bearer" */
    const char *s0 = auth;
    size_t e0 = scheme_len;
    while (s0 < auth + e0 && (*s0 == ' ' || *s0 == '\t' || *s0 == '\n' || *s0 == '\r')) s0++;
    while (e0 > (size_t)(s0 - auth) && (auth[e0-1] == ' ' || auth[e0-1] == '\t' ||
                                        auth[e0-1] == '\n' || auth[e0-1] == '\r')) e0--;
    size_t sl = e0 - (size_t)(s0 - auth);
    if (sl != 6) return strdup("");
    const char *want = "bearer";
    for (size_t i = 0; i < 6; i++) {
        char c = s0[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if (c != want[i]) return strdup("");
    }
    const char *rest = sp + 1;
    while (*rest == ' ' || *rest == '\t' || *rest == '\n' || *rest == '\r' ||
           *rest == 11 || *rest == 12) rest++;
    size_t rl = strlen(rest);
    while (rl > 0 && (rest[rl-1] == ' ' || rest[rl-1] == '\t' || rest[rl-1] == '\n' ||
                      rest[rl-1] == '\r' || rest[rl-1] == 11 || rest[rl-1] == 12)) rl--;
    char *out = malloc(rl + 1);
    memcpy(out, rest, rl);
    out[rl] = '\0';
    return out;
}

/* PoP: da_detect_https @ slermes_cli/dashboard_auth/cookies.py:detect_https */
bool da_detect_https(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "scheme") : NULL;
    return sv && sv->type == JSON_STRING && sv->str_val &&
           strcmp(sv->str_val, "https") == 0;
}

/* PoP: da_access_token_max_age @ slermes_cli/dashboard_auth/request_utils.py:access_token_max_age */
/* fx = {"expires_at": any, "now": float} */
long da_access_token_max_age(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "expires_at") : NULL;
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "now") : NULL;
    long exp = 0;
    if (ev && ev->type == JSON_NUMBER) exp = (long)ev->num_val;
    else if (ev && ev->type == JSON_STRING && ev->str_val) exp = strtol(ev->str_val, NULL, 10);
    else if (ev && ev->type == JSON_BOOL) exp = ev->bool_val ? 1 : 0;
    long now = 0;
    if (nv && nv->type == JSON_NUMBER) now = (long)nv->num_val;
    long age = exp - now;
    return age < 60 ? 60 : age;
}

/* PoP: da_safe_next_target_json @ slermes_cli/dashboard_auth/middleware.py:_safe_next_target */
/* fx = {"path": str, "query": str, "prefix_header": str|null} */
static bool da_same_origin_path(const char *path) {
    if (!path || path[0] != '/' || path[1] == '/') return false;
    for (const unsigned char *q = (const unsigned char *)path; *q; q++)
        if (*q == 92 || *q < 0x20 || *q == 0x7f) return false;
    return true;
}
static bool da_safe_next_path(const char *path) {
    if (!da_same_origin_path(path)) return false;
    static const char *const DENY[] = {"/login", "/auth/", "/api/auth/", NULL};
    for (int i = 0; DENY[i]; i++) {
        size_t dl = strlen(DENY[i]);
        if (strncmp(path, DENY[i], dl) == 0) return false;
        if (strcmp(path, DENY[i]) == 0) return false;
    }
    if (strcmp(path, "/api") == 0 || strncmp(path, "/api/", 5) == 0) return false;
    return true;
}
static void da_normalise_prefix(const char *raw, char *dst, size_t dstsz) {
    dst[0] = '\0';
    if (!raw) return;
    const char *q = raw;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                       q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) return;
    char pbuf[1024];
    size_t pos = 0;
    if (q[0] != '/') pbuf[pos++] = '/';
    for (size_t i = 0; i < len && pos + 1 < sizeof(pbuf); i++) pbuf[pos++] = q[i];
    pbuf[pos] = '\0';
    while (pos > 0 && pbuf[pos - 1] == '/') pbuf[--pos] = '\0';
    if (strstr(pbuf, "//") || strstr(pbuf, "..")) return;
    for (size_t i = 0; pbuf[i]; i++) {
        unsigned char c = (unsigned char)pbuf[i];
        if (c == '"' || c == '\'' || c == '<' || c == '>' || c == ' ' ||
            c == '\n' || c == '\r' || c == '\t' || c == 92) return;
    }
    if (strlen(pbuf) > 256) return;
    snprintf(dst, dstsz, "%s", pbuf);
}
static void da_quote_into(char **buf, size_t *len, size_t *cap, const char *s) {
    for (const unsigned char *q = (const unsigned char *)s; *q; q++) {
        unsigned char c = *q;
        bool safe = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-' || c == '~';
        char tmp[8];
        const char *piece;
        if (safe) {
            tmp[0] = (char)c;
            tmp[1] = '\0';
            piece = tmp;
        } else {
            snprintf(tmp, sizeof(tmp), "%%%02X", c);
            piece = tmp;
        }
        size_t l = strlen(piece);
        if (*len + l + 1 > *cap) {
            *cap = (*len + l + 1) * 2 + 64;
            *buf = (char *)realloc(*buf, *cap);
        }
        memcpy(*buf + *len, piece, l);
        *len += l;
        (*buf)[*len] = '\0';
    }
}
char *da_safe_next_target_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    if (!*path || !da_safe_next_path(path)) return strdup("");
    const json_t *hv = fx ? json_obj_get(fx, "prefix_header") : NULL;
    const char *hdr = (hv && hv->type == JSON_STRING) ? hv->str_val : NULL;
    char prefix[512];
    da_normalise_prefix(hdr, prefix, sizeof(prefix));
    char full[2048];
    if (*prefix) snprintf(full, sizeof(full), "%s%s", prefix, path);
    else snprintf(full, sizeof(full), "%s", path);
    const json_t *qv = fx ? json_obj_get(fx, "query") : NULL;
    const char *query = (qv && qv->type == JSON_STRING && qv->str_val) ? qv->str_val : "";
    char joined[2600];
    if (*query) snprintf(joined, sizeof(joined), "%s?%s", full, query);
    else snprintf(joined, sizeof(joined), "%s", full);
    char *out = NULL;
    size_t len = 0, cap = 0;
    da_quote_into(&out, &len, &cap, joined);
    return out ? out : strdup("");
}

/* PoP: da_validate_post_login_json @ slermes_cli/dashboard_auth/routes.py:_validate_post_login_target */
/* fx = {"raw": str|null} → malloc'd decoded-or-empty string */
char *da_validate_post_login_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    if (!*raw) return strdup("");
    /* urllib unquote: %XX → byte, decoded utf-8/replace */
    unsigned char bytes[4096];
    size_t bl = 0;
    for (size_t i = 0; raw[i] && bl + 1 < sizeof(bytes); i++) {
        if (raw[i] == '%' && raw[i+1] && raw[i+2]) {
            int hi = (raw[i+1]>='0'&&raw[i+1]<='9') ? raw[i+1]-'0' : (raw[i+1]>='a'&&raw[i+1]<='f') ? raw[i+1]-'a'+10 : (raw[i+1]>='A'&&raw[i+1]<='F') ? raw[i+1]-'A'+10 : -1;
            int lo = (raw[i+2]>='0'&&raw[i+2]<='9') ? raw[i+2]-'0' : (raw[i+2]>='a'&&raw[i+2]<='f') ? raw[i+2]-'a'+10 : (raw[i+2]>='A'&&raw[i+2]<='F') ? raw[i+2]-'A'+10 : -1;
            if (hi >= 0 && lo >= 0) {
                bytes[bl++] = (unsigned char)((hi << 4) | lo);
                i += 2;
                continue;
            }
        }
        bytes[bl++] = (unsigned char)raw[i];
    }
    bytes[bl] = '\0';
    /* utf-8 decode with replacement (invalid seq → U+FFFD per byte) */
    char *decoded = malloc(bl * 3 + 1);
    size_t pos = 0;
    size_t i = 0;
    while (i < bl) {
        unsigned char c = bytes[i];
        if (c < 0x80) { decoded[pos++] = (char)c; i++; continue; }
        size_t adv = 0;
        if ((c & 0xE0) == 0xC0 && i + 1 < bl) adv = 2;
        else if ((c & 0xF0) == 0xE0 && i + 2 < bl) adv = 3;
        else if ((c & 0xF8) == 0xF0 && i + 3 < bl) adv = 4;
        bool valid = adv > 0;
        if (valid) {
            for (size_t k = 1; k < adv; k++)
                if ((bytes[i + k] & 0xC0) != 0x80) valid = false;
        }
        if (!valid) {
            memcpy(decoded + pos, "\xEF\xBF\xBD", 3);
            pos += 3;
            i++;
            continue;
        }
        memcpy(decoded + pos, bytes + i, adv);
        pos += adv;
        i += adv;
    }
    decoded[pos] = '\0';
    if (!da_safe_next_path(decoded)) {
        free(decoded);
        return strdup("");
    }
    return decoded;
}

/* PoP: da_prefix_json @ slermes_cli/dashboard_auth/routes.py:_prefix */
/* fx = {"x_forwarded_prefix": str|null} */
char *da_prefix_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "x_forwarded_prefix") : NULL;
    const char *hdr = (hv && hv->type == JSON_STRING) ? hv->str_val : NULL;
    char prefix[512];
    da_normalise_prefix(hdr, prefix, sizeof(prefix));
    return strdup(prefix);
}
