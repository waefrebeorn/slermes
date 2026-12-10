/*
 * managed_tool_gateway.c — Name parity wrapper for Python tools/managed_tool_gateway.py
 *
 * NOTE: The C implementation lives in lib/libmangateway/managed_gateway.c, not here.
 * This file exists ONLY for name parity so that every Python module
 * has a correspondingly-named C file.
 *
 * Port of Python tools/managed_tool_gateway.py.
 * C implementation: lib/libmangateway/managed_gateway.c
 *
 * Managed-tool gateway helpers for Nous-hosted vendor passthroughs
 *
 * Key functions ported:
 *   gateway dispatch, tool backend selection helpers
 */
#include "hermes_core_types.h"

/* ── Fixture-shaped managed-gateway ports (batch 44) ───────────────── */

/* PoP: mtg44_auth_json_path_json @ tools/managed_tool_gateway.py:auth_json_path */
/* fx = {"home": str} */
char *mtg44_auth_json_path_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    char *out = NULL;
    char hn[1600];
    snprintf(hn, sizeof(hn), "%s", home);
    for (size_t hi = 0; hn[hi]; hi++)
        if (hn[hi] == '/') hn[hi] = '\\';
    asprintf(&out, "%s\\auth.json", hn);
    return out;
}

/* PoP: mtg44_get_tool_gateway_scheme_json @ tools/managed_tool_gateway.py:get_tool_gateway_scheme */
/* fx = {"env": str|null, "default_scheme": str} */
char *mtg44_get_tool_gateway_scheme_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env") : NULL;
    const char *raw = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    char scheme[512];
    {
        const char *q = raw;
        const char *defv = "";
        const json_t *dv = fx ? json_obj_get(fx, "default_scheme") : NULL;
        if (dv && dv->type == JSON_STRING && dv->str_val) defv = dv->str_val;
        if (!ev || ev->type == JSON_NULL) q = defv;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(scheme); i++) {
            unsigned char c = (unsigned char)q[i];
            scheme[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        scheme[pos] = '\0';
        if (!scheme[0]) snprintf(scheme, sizeof(scheme), "%s", defv);
    }
    if (strcmp(scheme, "http") != 0 && strcmp(scheme, "https") != 0)
        return strdup("exc:ValueError:TOOL_GATEWAY_SCHEME must be 'http' or 'https'");
    return strdup(scheme);
}

/* PoP: mtg44_build_vendor_gateway_url_json @ tools/managed_tool_gateway.py:build_vendor_gateway_url */
/* fx = {"vendor": str, "vendor_env": str|null, "domain_env": str|null, "scheme": str, "default_domain": str} */
char *mtg44_build_vendor_gateway_url_json(const json_t *fx) {
    const char *vendor = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "vendor");
        if (v && v->type == JSON_STRING && v->str_val) vendor = v->str_val;
    }
    const json_t *vev = fx ? json_obj_get(fx, "vendor_env") : NULL;
    const char *vraw = (vev && vev->type == JSON_STRING && vev->str_val) ? vev->str_val : "";
    char explicit[1200];
    {
        const char *q = vraw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        while (len > 0 && q[len-1] == '/') len--;
        if (len >= sizeof(explicit)) len = sizeof(explicit) - 1;
        memcpy(explicit, q, len);
        explicit[len] = '\0';
    }
    if (explicit[0]) return strdup(explicit);
    const json_t *dev = fx ? json_obj_get(fx, "domain_env") : NULL;
    const char *draw = (dev && dev->type == JSON_STRING && dev->str_val) ? dev->str_val : "";
    char domain[1024];
    {
        const char *q = draw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == '/') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                            q[len-1] == '\r' || q[len-1] == '/')) len--;
        if (len >= sizeof(domain)) len = sizeof(domain) - 1;
        memcpy(domain, q, len);
        domain[len] = '\0';
    }
    if (!domain[0]) {
        const json_t *dd = fx ? json_obj_get(fx, "default_domain") : NULL;
        snprintf(domain, sizeof(domain), "%s",
                 (dd && dd->type == JSON_STRING && dd->str_val) ? dd->str_val : "");
    }
    const json_t *sv = fx ? json_obj_get(fx, "scheme") : NULL;
    const char *scheme = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    char *out = NULL;
    asprintf(&out, "%s://%s-gateway.%s", scheme, vendor, domain);
    return out;
}
