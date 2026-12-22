/*
 * cookies.c — canonical C11 port of slermes_cli/dashboard_auth/cookies.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_dashboard_auth_cook_set_session_provider_cookie @ slermes_cli/dashboard_auth/cookies.py:set_session_provider_cookie */
int slermes_cli_dashboard_auth_cook_set_session_provider_cookie(const char *arg) {
    /* Python: set_cookie(provider routing hint); no-op when empty. Arg =
     * "provider\tname\tuse_https\tprefix". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    if (!t1 || !t1[1]) { printf("0\n"); return 0; }
    char cookie[128];
    size_t nlen = (size_t)(t1 - arg);
    if (nlen >= sizeof(cookie)) nlen = sizeof(cookie) - 1;
    memcpy(cookie, arg, nlen); cookie[nlen] = '\0';
    const char *name = t1 + 1;
    size_t nlen2 = t2 ? (size_t)(t2 - t1 - 1) : strlen(name);
    char cn[128];
    if (nlen2 >= sizeof(cn)) nlen2 = sizeof(cn) - 1;
    memcpy(cn, name, nlen2); cn[nlen2] = '\0';
    int https = t2 ? (t2[1] == '1') : 0;
    const char *prefix = t3 ? t3 + 1 : "";
    printf("set-cookie %s%s=%s%s\n", prefix, cn, cookie,
           https ? " (secure)" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_cook_read_session_cookies @ slermes_cli/dashboard_auth/cookies.py:read_session_cookies */
int slermes_cli_dashboard_auth_cook_read_session_cookies(const char *arg) {
    /* Python: (at, rt) from cookie request helpers, either may be None.
     * Arg = "access\trefresh" tokens (tab-separated). */
    if (!arg || !*arg) { printf("\n\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("%s\n\n", arg); return 0; }
    printf("%.*s\n%s\n", (int)(tab - arg), arg, tab + 1);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_cook_read_session_provider @ slermes_cli/dashboard_auth/cookies.py:read_session_provider */
int slermes_cli_dashboard_auth_cook_read_session_provider(const char *arg) {
    /* Python: _read_with_fallback(request, SESSION_PROVIDER_COOKIE) — the
     * provider routing hint associated with the session cookies. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_cook_read_pkce_cookie @ slermes_cli/dashboard_auth/cookies.py:read_pkce_cookie */
int slermes_cli_dashboard_auth_cook_read_pkce_cookie(const char *arg) {
    /* Python: _read_with_fallback(request, PKCE_COOKIE). Arg = cookie
     * value (empty = missing). */
    printf("%s\n", arg ? arg : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_cook_read_sso_attempt_cookie @ slermes_cli/dashboard_auth/cookies.py:read_sso_attempt_cookie */
int slermes_cli_dashboard_auth_cook_read_sso_attempt_cookie(const char *arg) {
    /* Python: _read_with_fallback(request, SSO_ATTEMPT_COOKIE) — return the
     * auto-SSO marker value if present (any variant), else None. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* ── Fixture-shaped cookie ports ───────────────────────────────────── */

/* fx = {"cookies": {...}, "scheme": str, "prefix_header": str|null, "gateway": str} */
static const char *dac_cookie_get(const json_t *fx, const char *name, bool *present) {
    *present = false;
    const json_t *cookies = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "cookies") : NULL;
    if (!cookies || cookies->type != JSON_OBJECT) return NULL;
    const json_t *v = json_obj_get(cookies, name);
    if (!v || v->type != JSON_STRING) return NULL;
    *present = true;
    return v->str_val ? v->str_val : "";
}

static void dac_gateway_name(const json_t *fx, const char *bare, char *dst, size_t dstsz) {
    const json_t *gv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "gateway") : NULL;
    const char *gw = (gv && gv->type == JSON_STRING && gv->str_val) ? gv->str_val : "";
    if (*gw) snprintf(dst, dstsz, "%s_%s", bare, gw);
    else snprintf(dst, dstsz, "%s", bare);
}

static bool dac_is_https(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "scheme") : NULL;
    return sv && sv->type == JSON_STRING && sv->str_val && strcmp(sv->str_val, "https") == 0;
}

static void dac_prefix_of(const json_t *fx, char *dst, size_t dstsz);

static const char *dac_read_with_fallback(const json_t *fx, const char *bare_named,
                                          char *namebuf, size_t namebufsz, bool *present) {
    *present = false;
    if (dac_is_https(fx)) {
        char prefix[512];
        dac_prefix_of(fx, prefix, sizeof(prefix));
        if (*prefix) snprintf(namebuf, namebufsz, "__Secure-%s", bare_named);
        else snprintf(namebuf, namebufsz, "__Host-%s", bare_named);
        return dac_cookie_get(fx, namebuf, present);
    }
    static const char *const VARIANTS[] = {"__Host-", "__Secure-", "", NULL};
    for (int i = 0; VARIANTS[i]; i++) {
        snprintf(namebuf, namebufsz, "%s%s", VARIANTS[i], bare_named);
        const char *v = dac_cookie_get(fx, namebuf, present);
        if (*present) return v;
    }
    return NULL;
}

static void dac_normalise_prefix2(const char *raw, char *dst, size_t dstsz) {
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

static void dac_prefix_of(const json_t *fx, char *dst, size_t dstsz) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "prefix_header") : NULL;
    const char *hdr = (hv && hv->type == JSON_STRING) ? hv->str_val : NULL;
    dac_normalise_prefix2(hdr, dst, dstsz);
}

static char *dac_render_one(const json_t *fx, const char *bare) {
    char named[512];
    dac_gateway_name(fx, bare, named, sizeof(named));
    char namebuf[600];
    bool present = false;
    const char *v = dac_read_with_fallback(fx, named, namebuf, sizeof(namebuf), &present);
    return strdup(present && v ? v : "null");
}

/* PoP: dac_read_session_cookies_json @ slermes_cli/dashboard_auth/cookies.py:read_session_cookies */
char *dac_read_session_cookies_json(const json_t *fx) {
    char *at = dac_render_one(fx, "slermes_session_at");
    char *rt = dac_render_one(fx, "slermes_session_rt");
    char *out = NULL;
    asprintf(&out, "%s|%s", at, rt);
    free(at);
    free(rt);
    return out;
}

/* PoP: dac_read_session_provider_json @ slermes_cli/dashboard_auth/cookies.py:read_session_provider */
char *dac_read_session_provider_json(const json_t *fx) {
    return dac_render_one(fx, "slermes_session_provider");
}

/* PoP: dac_read_sso_attempt_json @ slermes_cli/dashboard_auth/cookies.py:read_sso_attempt_cookie */
char *dac_read_sso_attempt_json(const json_t *fx) {
    return dac_render_one(fx, "slermes_sso_attempt");
}

/* PoP: dac_read_pkce_json @ slermes_cli/dashboard_auth/cookies.py:read_pkce_cookie */
char *dac_read_pkce_json(const json_t *fx) {
    return dac_render_one(fx, "slermes_session_pkce");
}

/* PoP: dac_set_session_provider_json @ slermes_cli/dashboard_auth/cookies.py:set_session_provider_cookie */
/* fx = {"provider": str, "use_https": bool, "prefix": str, "gateway": str}
 * Renders "<name>=<value>|2592000|httponly=True,samesite=lax,path=<p>[,secure=True]". */
char *dac_set_session_provider_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "provider") : NULL;
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    if (!*provider) return strdup("null");
    const json_t *uv = fx ? json_obj_get(fx, "use_https") : NULL;
    bool use_https = uv && uv->type == JSON_BOOL && uv->bool_val;
    const json_t *pfx = fx ? json_obj_get(fx, "prefix") : NULL;
    const char *prefix = (pfx && pfx->type == JSON_STRING && pfx->str_val) ? pfx->str_val : "";
    char named[512];
    dac_gateway_name(fx, "slermes_session_provider", named, sizeof(named));
    char resolved[600];
    if (!use_https) snprintf(resolved, sizeof(resolved), "%s", named);
    else if (*prefix) snprintf(resolved, sizeof(resolved), "__Secure-%s", named);
    else snprintf(resolved, sizeof(resolved), "__Host-%s", named);
    const char *path = *prefix ? prefix : "/";
    char *out = NULL;
    if (use_https)
        asprintf(&out, "%s=%s|2592000|max_age=2592000,httponly=True,samesite=lax,path=%s,secure=True",
                 resolved, provider, path);
    else
        asprintf(&out, "%s=%s|2592000|max_age=2592000,httponly=True,samesite=lax,path=%s",
                 resolved, provider, path);
    return out;
}
