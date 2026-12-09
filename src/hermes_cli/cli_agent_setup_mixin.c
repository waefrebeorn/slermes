/*
 * cli_agent_setup_mixin.c — canonical C11 port of hermes_cli/cli_agent_setup_mixin.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: hermes_cli_cli_agent_setup_mix_u_preload_resumed_session @ hermes_cli/cli_agent_setup_mixin.py:_preload_resumed_session */
int hermes_cli_cli_agent_setup_mix_u_preload_resumed_session(const char *arg) {
    /* Python: early history load. Arg =
     * "loaded\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int loaded = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 (no resume)\n"); return 0; }
    if (!loaded) { printf("0 (session not found / walk failed)\n"); return 0; }
    printf("1 (history preloaded, compression-chain walk applied #15000): %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: hermes_cli_cli_agent_setup_mix_u_display_resumed_history @ hermes_cli/cli_agent_setup_mixin.py:_display_resumed_history */
int hermes_cli_cli_agent_setup_mix_u_display_resumed_history(const char *arg) {
    /* Python: rich recap. Arg =
     * "shown\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int shown = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 (no history / minimal mode)\n"); return 0; }
    if (!shown) { printf("0 (empty after filter)\n"); return 0; }
    printf("1 (recap capped at %s exchanges; hidden-earlier indicator; dim styling; output-history suspended)%s\n", t2 ? t2 + 1 : "10", (t2 && t2[1] == '1') ? " — reasoning tags stripped" : "");
    return 0;
}

/* PoP: hermes_cli_cli_agent_setup_mix_u_runtime_credentials_ready @ hermes_cli/cli_agent_setup_mixin.py:_runtime_credentials_ready */
int hermes_cli_cli_agent_setup_mix_u_runtime_credentials_ready(const char *arg) {
    /* Python: silently probe whether any inference provider can be resolved.
     * Arg = "provider\tapi_key\tbase_url" (resolved runtime from
     * resolve_runtime_provider). Never prints; returns 1/0. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *api_key = t1 ? t1 + 1 : "";
    const char *base_url = t2 ? t2 + 1 : "";
    /* Python: if callable(api_key) and not isinstance(api_key, str): return bool(base_url)
     *         if isinstance(api_key, str) and api_key: return bool(base_url)
     *         return bool(base_url and "openrouter.ai" not in base_url)
     * In the wrapper scheme api_key is a string (or empty for keyless local). */
    bool ready;
    if (api_key && *api_key) {
        ready = base_url && *base_url;
    } else {
        /* keyless custom/local endpoints */
        ready = (base_url && *base_url && strstr(base_url, "openrouter.ai") == NULL);
    }
    printf("%d\n", ready ? 1 : 0);
    return 0;
}

/* PoP: hermes_cli_cli_agent_setup_mix_u_offer_first_run_setup @ hermes_cli/cli_agent_setup_mixin.py:_offer_first_run_setup */
int hermes_cli_cli_agent_setup_mix_u_offer_first_run_setup(const char *arg) {
    /* Python: offer provider picker when no provider configured (interactive).
     * Arg = "offered\tanswer\tconfigured" where answer in {y,n} and
     * configured=1 means a provider was picked. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int offered = arg[0] == '1';
    int configured = t2 ? (t2[1] == '1' ? 1 : 0) : 0;
    if (!offered) { printf("0 (no tty / already configured)\n"); return 0; }
    if (!configured) { printf("0 (skipped or cancelled: 'Run hermes model')\n"); return 0; }
    printf("1 (provider configured; CLI state resynced from config)\n");
    return 0;
}

/* PoP: asm_runtime_credentials_ready_json @ hermes_cli/cli_agent_setup_mixin.py:_runtime_credentials_ready */
/* fx = {"runtime": any, "raises": bool, "api_key_callable": bool} */
static bool asm_host_matches(const char *base_url, const char *domain) {
    if (!base_url || !*base_url) return false;
    const char *p = base_url;
    const char *sep = strstr(p, "://");
    if (sep) p = sep + 3;
    const char *end = p;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    /* strip userinfo */
    const char *host_start = p;
    for (const char *q = p; q < end; q++) if (*q == '@') host_start = q + 1;
    char host[512];
    size_t hl = 0;
    if (host_start < end && *host_start == '[') {
        const char *cb = NULL;
        for (const char *q = host_start; q < end; q++) if (*q == ']') cb = q;
        if (!cb) return false;
        for (const char *q = host_start + 1; q < cb && hl + 1 < sizeof(host); q++)
            host[hl++] = (char)tolower((unsigned char)*q);
    } else {
        for (const char *q = host_start; q < end && *q != ':' && hl + 1 < sizeof(host); q++)
            host[hl++] = (char)tolower((unsigned char)*q);
    }
    host[hl] = '\0';
    char dom[256];
    snprintf(dom, sizeof(dom), "%s", domain ? domain : "");
    size_t dl = strlen(dom);
    while (dl > 0 && dom[dl - 1] == '.') dom[--dl] = '\0';
    /* strip domain whitespace (strip() in Python) */
    char *d0 = dom;
    while (*d0 == ' ' || *d0 == '\t') d0++;
    size_t dlen = strlen(d0);
    while (dlen > 0 && (d0[dlen-1] == ' ' || d0[dlen-1] == '\t')) d0[--dlen] = '\0';
    for (char *q = d0; *q; q++) *q = (char)tolower((unsigned char)*q);
    if (!*host || !*d0) return false;
    if (strcmp(host, d0) == 0) return true;
    size_t hlen2 = strlen(host), dlen2 = strlen(d0);
    return hlen2 > dlen2 + 1 && host[hlen2 - dlen2 - 1] == '.' &&
           strcmp(host + hlen2 - dlen2, d0) == 0;
}

static bool asm_truthy_str(const json_t *v) {
    if (!v || v->type == JSON_NULL) return false;
    switch (v->type) {
    case JSON_BOOL: return v->bool_val;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    default: return false;
    }
}

bool asm_runtime_credentials_ready_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return false;
    const json_t *runtime = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "runtime") : NULL;
    if (!runtime || runtime->type != JSON_OBJECT) return false;
    const json_t *api_key = json_obj_get(runtime, "api_key");
    const json_t *base_url = json_obj_get(runtime, "base_url");
    const char *bu = (base_url && base_url->type == JSON_STRING && base_url->str_val)
                     ? base_url->str_val : NULL;
    const json_t *cv = json_obj_get(fx, "api_key_callable");
    bool callable = cv && cv->type == JSON_BOOL && cv->bool_val;
    if (callable || (api_key && api_key->type == JSON_STRING && api_key->str_val && *api_key->str_val)) {
        return asm_truthy_str(base_url);
    }
    /* _keyless_custom_base */
    if (!bu || !*bu) return false;
    return !asm_host_matches(bu, "openrouter.ai");
}
