/* gate: agent_auxiliary_client_py__resolve_compression_fast_lane
 * Wired harness (was a traced copy calling the port with a
 * single const char* -- wrong signature, never linked).
 * The port takes caller-normalized seams; the harness mirrors
 * Python's _fallback_provider_from_label + _normalize_aux_provider
 * (strip/lower, custom: suffix, codex->openai-codex; alias-table
 * and "main" arms unmeasured -- fixture providers are identity
 * under the alias table) and _fast_lane_config_fields
 * (non_reasoning == reasoning_effort parses to enabled False,
 * i.e. "none" for the fixture values used).
 * Fixture {"actual_provider","actual_model","requested_provider",
 * "requested_model","config":{...}}.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"

extern int resolve_compression_fast_lane(const char *actual_provider_norm,
                                         const char *actual_model,
                                         const char *provider_norm,
                                         const char *cfg_provider,
                                         const char *cfg_model,
                                         int non_reasoning,
                                         const char *requested_provider,
                                         const char *requested_model);

static void trim_lower(const char *s, char *out, size_t cap) {
    size_t n = 0;
    if (!s) { out[0] = '\0'; return; }
    while (*s == ' ' || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
    size_t len = strlen(s);
    while (len && (s[len-1] == ' ' || s[len-1] == 9 || s[len-1] == 10 ||
                   s[len-1] == 13 || s[len-1] == 11 || s[len-1] == 12)) len--;
    for (size_t i = 0; i < len && n + 1 < cap; i++)
        out[n++] = (char)tolower((unsigned char)s[i]);
    out[n] = '\0';
}

static void aux_normalize(const char *in, char *out, size_t cap) {
    char buf[512];
    trim_lower(in && in[0] ? in : "auto", buf, sizeof(buf));
    if (strncmp(buf, "custom:", 7) == 0) {
        char suf[512];
        trim_lower(buf + 7, suf, sizeof(suf));
        if (!suf[0]) { snprintf(out, cap, "custom"); return; }
        snprintf(out, cap, "%s", suf);
        return;
    }
    if (strcmp(buf, "codex") == 0) { snprintf(out, cap, "openai-codex"); return; }
    /* "main" resolution + alias table: unmeasured arms (fixtures
     * avoid them; identity for the providers used). */
    snprintf(out, cap, "%s", buf);
}

static void fallback_label(const char *label, char *out, size_t cap) {
    out[0] = '\0';
    if (!label) return;
    /* (?:fallback_chain\[\d+\]|fallback_providers\[\d+\]|main-agent)\(([^)]+)\)$ */
    const char *p = label;
    const char *open = NULL;
    if (strncmp(p, "main-agent(", 11) == 0) open = p + 10;
    else if (strncmp(p, "fallback_chain[", 15) == 0 || strncmp(p, "fallback_providers[", 19) == 0) {
        const char *br = strchr(p, '[');
        const char *cl = br ? strchr(br, ']') : NULL;
        if (cl && cl[1] == '(') open = cl + 1;
    }
    if (open) {
        const char *close = strchr(open + 1, ')');
        if (close && close[1] == '\0') {
            char inner[512];
            size_t n = (size_t)(close - (open + 1));
            if (n >= sizeof(inner)) n = sizeof(inner) - 1;
            memcpy(inner, open + 1, n);
            inner[n] = '\0';
            trim_lower(inner, out, cap);
            /* Python .strip() only (no lower) --providers here are
             * lowercase already; aux_normalize lowers next anyway. */
            return;
        }
    }
    trim_lower(label, out, cap);
}

static const char *fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("resolve_compression_fast_lane");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *actual_provider = fx_str(fx, "actual_provider");
    const char *actual_model = fx_str(fx, "actual_model");
    const char *req_provider = fx_str(fx, "requested_provider");
    const char *req_model = fx_str(fx, "requested_model");
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    /* _fast_lane_config_fields */
    char cfg_prov[512], cfg_mod[512];
    trim_lower(fx_str(cfg, "provider"), cfg_prov, sizeof(cfg_prov));
    {
        const char *cm = fx_str(cfg, "model");
        snprintf(cfg_mod, sizeof(cfg_mod), "%s", cm ? cm : "");
        /* strip() only */
        char *s = cfg_mod;
        while (*s == ' ' || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
        if (s != cfg_mod) memmove(cfg_mod, s, strlen(s) + 1);
        size_t L = strlen(cfg_mod);
        while (L && (cfg_mod[L-1] == ' ' || cfg_mod[L-1] == 9 || cfg_mod[L-1] == 10 ||
                     cfg_mod[L-1] == 13 || cfg_mod[L-1] == 11 || cfg_mod[L-1] == 12))
            cfg_mod[--L] = '\0';
    }
    const char *effort = fx_str(cfg, "reasoning_effort");
    int non_reasoning = (effort && strcmp(effort, "none") == 0) ? 1 : 0;
    /* provider (for provider_norm): requested.strip().lower() or cfg_provider */
    char prov_sel[512];
    {
        char rp[512];
        trim_lower(req_provider, rp, sizeof(rp));
        snprintf(prov_sel, sizeof(prov_sel), "%s", rp[0] ? rp : cfg_prov);
    }
    char label[512], actual_norm[512], provider_norm[512];
    fallback_label(actual_provider, label, sizeof(label));
    aux_normalize(label, actual_norm, sizeof(actual_norm));
    aux_normalize(prov_sel, provider_norm, sizeof(provider_norm));
    int r = resolve_compression_fast_lane(actual_norm, actual_model,
                                          provider_norm, cfg_prov, cfg_mod,
                                          non_reasoning, req_provider, req_model);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("resolve_compression_fast_lane");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s resolve_compression_fast_lane <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
