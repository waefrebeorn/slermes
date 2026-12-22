/*
 * prefix.c — canonical C11 port of slermes_cli/dashboard_auth/prefix.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_dashboard_auth_pref_u_warn_if_malformed_prefix @ slermes_cli/dashboard_auth/prefix.py:_warn_if_malformed_prefix */
int slermes_cli_dashboard_auth_pref_u_warn_if_malformed_prefix(const char *arg) {
    /* Python: warn once per (cleaned, reason). Arg = "raw\treason". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *raw = arg;
    while (*raw == ' ') raw++;
    if (!*raw) { printf("\n"); return 0; }
    fprintf(stderr, "X-Forwarded-Prefix header %s was ignored because %s. Dashboard URLs will be generated without a reverse-proxy path prefix.\n",
            raw, tab ? tab + 1 : "invalid");
    printf("warned\n");
    return 0;
}

/* ── Fixture-shaped prefix ports (batch 26) ────────────────────────── */

static bool px26_has_reject(const char *s) {
    for (size_t i = 0; s && s[i]; i++) {
        char c = s[i];
        if (c == '"' || c == '<' || c == '\'' || c == ' ' || c == '\r' ||
            c == '\\' || c == '>' || c == '\t' || c == '\n') return true;
    }
    return false;
}

static void px26_strip_into(const char *s, char *buf, size_t bufsz) {
    const char *q = s ? s : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    if (len >= bufsz) len = bufsz - 1;
    memcpy(buf, q, len);
    buf[len] = '\0';
}

/* PoP: px26_normalise_prefix_json @ slermes_cli/dashboard_auth/prefix.py:normalise_prefix */
/* fx = {"raw": str|null} */
char *px26_normalise_prefix_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char p[1200];
    px26_strip_into(raw, p, sizeof(p));
    if (!*p) return strdup("");
    char buf[1400];
    if (p[0] != '/') snprintf(buf, sizeof(buf), "/%s", p);
    else snprintf(buf, sizeof(buf), "%s", p);
    size_t len = strlen(buf);
    while (len > 1 && buf[len-1] == '/') buf[--len] = '\0';
    if (strstr(buf, "//") || strstr(buf, "..") || px26_has_reject(buf))
        return strdup("");
    if (len > 256) return strdup("");
    return strdup(buf);
}

/* PoP: px26_load_section_json @ slermes_cli/dashboard_auth/prefix.py:_load_dashboard_section */
/* fx = {"config": any, "raises": bool} → json dumps of section */
char *px26_load_section_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("{}");
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    if (!cfg || cfg->type != JSON_OBJECT) return strdup("{}");
    const json_t *sec = json_obj_get(cfg, "dashboard");
    if (!sec || sec->type != JSON_OBJECT) return strdup("{}");
    char *d = json_dumps_default(sec);
    return d ? d : strdup("{}");
}

static char *px26_normalise_public_url(const char *raw) {
    if (!raw) return strdup("");
    char url[1200];
    px26_strip_into(raw, url, sizeof(url));
    if (!*url || px26_has_reject(url)) return strdup("");
    /* urlparse subset: scheme://netloc */
    const char *sep = strstr(url, "://");
    if (!sep) return strdup("");
    size_t slen = (size_t)(sep - url);
    char scheme[32];
    if (slen >= sizeof(scheme)) return strdup("");
    memcpy(scheme, url, slen);
    scheme[slen] = '\0';
    for (size_t i = 0; scheme[i]; i++)
        if (scheme[i] >= 'A' && scheme[i] <= 'Z') scheme[i] += 32;
    if (strcmp(scheme, "http") != 0 && strcmp(scheme, "https") != 0)
        return strdup("");
    const char *rest = sep + 3;
    if (!*rest) return strdup("");
    size_t len = strlen(url);
    while (len > 0 && url[len-1] == '/') url[--len] = '\0';
    return strdup(url);
}

/* PoP: px26_resolve_public_url_json @ slermes_cli/dashboard_auth/prefix.py:resolve_public_url */
/* fx = {"has_own": bool, "own": str, "env_raw": str, "config": {...}|null} */
char *px26_resolve_public_url_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "has_own") : NULL;
    if (hv && hv->type == JSON_BOOL && hv->bool_val) {
        const json_t *ov = json_obj_get(fx, "own");
        return strdup((ov && ov->type == JSON_STRING && ov->str_val) ? ov->str_val : "");
    }
    const json_t *ev = fx ? json_obj_get(fx, "env_raw") : NULL;
    const char *env_raw = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    char *clean = px26_normalise_public_url(env_raw);
    if (*clean) return clean;
    free(clean);
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *sec = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "dashboard") : NULL;
    const json_t *pv = sec && sec->type == JSON_OBJECT ? json_obj_get(sec, "public_url") : NULL;
    char cfg_raw[1200];
    if (pv && pv->type == JSON_STRING && pv->str_val) snprintf(cfg_raw, sizeof(cfg_raw), "%s", pv->str_val);
    else if (pv && pv->type == JSON_NUMBER) {
        double d = pv->num_val;
        if (d == (double)(long long)d) snprintf(cfg_raw, sizeof(cfg_raw), "%lld", (long long)d);
        else snprintf(cfg_raw, sizeof(cfg_raw), "%.15g", d);
    } else if (pv && pv->type == JSON_BOOL) snprintf(cfg_raw, sizeof(cfg_raw), "%s", pv->bool_val ? "True" : "False");
    else snprintf(cfg_raw, sizeof(cfg_raw), "");
    return px26_normalise_public_url(cfg_raw);
}
