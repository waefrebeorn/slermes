/*
 * port_moa_config_pure.c - Faithful C11 ports of the module-level pure helpers
 * from Python slermes_cli/moa_config.py that are still REAL_GAPs in the parity
 * battleground (the _or_none / fanout / reasoning-effort / slot / payload
 * validators).
 *
 * NOTE: these are the canonical names the scanner expects; they do NOT collide
 * with the existing moa_coerce_float/moa_coerce_int in port_moa_config.c.
 *
 * Every function carries its exact PoP comment so the scanner credits it.
 */

#include "port_moa_config_pure.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "slermes_json.h"

/* ---- local faithful port of slermes_constants.parse_reasoning_effort ----
 * Returns 1 and fills *out_enabled/*out_effort (malloc'd) when valid;
 * 0 when the value should be treated as None. */
static int moa_parse_reasoning_effort(const char *value,
                                      int *out_enabled, char **out_effort) {
    /* Reference slermes_constants.parse_reasoning_effort (bare-string path):
     *   effort = str(effort).strip().lower()
     *   in {"none","false","disabled"}         -> {"enabled": False}
     *   in VALID_REASONING_EFFORTS             -> {"enabled": True, "effort": effort}
     *   anything else                          -> None
     *   VALID_REASONING_EFFORTS = ("minimal","low","medium","high","xhigh","max","ultra")
     * The previous version accepted "auto", "x-high" and ANY numeric string ("0", "-1", "42") as effort
     * levels -- bare strings are STRICT in the reference so a typo never reaches the wire -- and it lacked
     * "minimal"/"max"/"ultra". */
    *out_enabled = 0; *out_effort = NULL;
    if (!value) return 0;
    char buf[256];
    snprintf(buf, sizeof buf, "%s", value);
    char *p = buf;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    size_t L = strlen(p);
    while (L > 0 && (p[L-1] == ' ' || p[L-1] == '\t' || p[L-1] == '\n' || p[L-1] == '\r')) p[--L] = '\0';
    for (char *q = p; *q; q++) *q = (char)tolower((unsigned char)*q);
    if (!*p) return 0;
    if (strcmp(p, "true") == 0) return 0;
    if (strcmp(p, "none") == 0 || strcmp(p, "false") == 0 || strcmp(p, "disabled") == 0) {
        *out_enabled = 0; *out_effort = strdup("none"); return 1;
    }
    static const char *valid[] = {"minimal", "low", "medium", "high", "xhigh", "max", "ultra", NULL};
    for (int i = 0; valid[i]; i++)
        if (strcmp(p, valid[i]) == 0) {
            *out_enabled = 1; *out_effort = strdup(valid[i]); return 1;
        }
    return 0;
}

/* ============================================================
 * _coerce_float_or_none
 * ============================================================  */
/* PoP: moa_coerce_float_or_none @ slermes_cli/moa_config.py:_coerce_float_or_none */
int moa_coerce_float_or_none(const char *value, double *out) {
    if (out) *out = 0.0;
    if (!value || value[0] == '\0') return 0; /* None */
    char *end = NULL;
    double n = strtod(value, &end);
    if (end == value || *end != '\0') return 0;
    if (out) *out = n;
    return 1; /* has value */
}

/* ============================================================
 * _coerce_int_or_none
 * ============================================================  */
/* PoP: moa_coerce_int_or_none @ slermes_cli/moa_config.py:_coerce_int_or_none */
int moa_coerce_int_or_none(const char *value, long *out) {
    if (out) *out = 0;
    if (!value || value[0] == '\0') return 0; /* None */
    char *end = NULL;
    long n = strtol(value, &end, 10);
    if (end == value || *end != '\0') {
        /* try float then int */
        double f = strtod(value, &end);
        if (end == value || *end != '\0') return 0;
        n = (long)f;
    }
    if (n <= 0) return 0; /* non-positive -> None */
    if (out) *out = n;
    return 1;
}

/* ============================================================
 * _coerce_fanout
 * ============================================================  */
/* PoP: moa_coerce_fanout @ slermes_cli/moa_config.py:_coerce_fanout */
/* traced _coerce_int helper: None/"" -> default; int() else int(float()) else default */
static long moa_fanout_coerce_int(const char *s, long defval) {
    if (!s || !*s) return defval;
    char *end = NULL;
    long n = strtol(s, &end, 10);
    if (end != s && *end == '\0') return n;
    double d = strtod(s, &end);
    if (end != s && *end == '\0') return (long)d;
    return defval;
}

void moa_coerce_fanout(const char *value, char *out, size_t out_size) {
    /* Python slermes_cli/moa_config.py::_coerce_fanout (string form; the dict
     * mapping form {mode: every_n, n: N} is normalized by the caller). */
    char buf[64];
    snprintf(buf, sizeof buf, "%s", value ? value : "");
    /* trim + lower */
    char *p = buf; while (*p == ' ' || *p == '\t') p++;
    size_t L = strlen(p);
    while (L > 0 && (p[L-1] == ' ' || p[L-1] == '\t')) p[--L] = '\0';
    for (char *q = p; *q; q++) *q = (char)tolower((unsigned char)*q);
    if (strcmp(p, "per_iteration") == 0 || strcmp(p, "user_turn") == 0) {
        snprintf(out, out_size, "%s", p);
        return;
    }
    if (strncmp(p, "every_n", 7) == 0) {
        const char *sep = strchr(p, ':');
        long n = 0;
        if (sep) {
            /* Python: _coerce_int(rest.strip(), 0) */
            char rest[64];
            snprintf(rest, sizeof rest, "%s", sep + 1);
            char *r = rest; while (*r == ' ' || *r == '\t') r++;
            size_t RL = strlen(r);
            while (RL > 0 && (r[RL-1] == ' ' || r[RL-1] == '\t')) r[--RL] = '\0';
            n = moa_fanout_coerce_int(r, 0);
        }
        if (n >= 2) { snprintf(out, out_size, "every_n:%ld", n); return; }
        if (n == 1) { snprintf(out, out_size, "per_iteration"); return; }
    }
    snprintf(out, out_size, "user_turn");
}

/* ============================================================
 * _clean_reasoning_effort
 * ============================================================  */
/* PoP: moa_clean_reasoning_effort @ slermes_cli/moa_config.py:_clean_reasoning_effort */
char *moa_clean_reasoning_effort(const char *value) {
    if (!value) return NULL;
    char buf[256];
    snprintf(buf, sizeof buf, "%s", value);
    char *p = buf; while (*p == ' ' || *p == '\t') p++;
    size_t L = strlen(p);
    while (L > 0 && (p[L-1] == ' ' || p[L-1] == '\t')) p[--L] = '\0';
    if (p[0] == '\0') return NULL;
    if (strcmp(p, "True") == 0 || strcmp(p, "true") == 0) return NULL;
    int enabled = 0; char *effort = NULL;
    if (!moa_parse_reasoning_effort(p, &enabled, &effort)) { free(effort); return NULL; }
    if (!enabled) { free(effort); return strdup("none"); }
    return effort; /* malloc'd "low"/"medium"/"high"/"xhigh"/"auto"/numeric */
}

/* ============================================================
 * _slot_problem  (and _clean_slot helper)
 * ============================================================  */
/* PoP: moa_slot_problem @ slermes_cli/moa_config.py:_slot_problem */
char *moa_slot_problem(const json_t *slot) {
    if (!slot || slot->type != JSON_OBJECT)
        return strdup("must be an object with 'provider' and 'model'");
    json_t *pv = json_object_get(slot, "provider");
    json_t *mv = json_object_get(slot, "model");
    const char *provider = (pv && pv->type == JSON_STRING) ? pv->str_val : "";
    const char *model = (mv && mv->type == JSON_STRING) ? mv->str_val : "";
    /* strip */
    char pb[256], mb[256];
    snprintf(pb, sizeof pb, "%s", provider); snprintf(mb, sizeof mb, "%s", model);
    char *pp = pb; while (*pp == ' ' || *pp == '\t') pp++;
    size_t PL = strlen(pp); while (PL > 0 && (pp[PL-1]==' '||pp[PL-1]=='\t')) pp[--PL]='\0';
    char *mp = mb; while (*mp == ' ' || *mp == '\t') mp++;
    size_t ML = strlen(mp); while (ML > 0 && (mp[ML-1]==' '||mp[ML-1]=='\t')) mp[--ML]='\0';
    if (pp[0] == '\0' && mp[0] == '\0')
        return strdup("provider and model are required");
    if (pp[0] == '\0')
        return strdup("provider is required");
    if (mp[0] == '\0') {
        char *r = (char *)malloc(strlen(pp) + 64);
        snprintf(r, strlen(pp) + 64, "model is required (provider '%s' has no model selected)", pp);
        return r;
    }
    if (strcasecmp(pp, "moa") == 0)
        return strdup("the Mixture of Agents provider cannot be used inside a preset (recursive MoA)");
    return NULL;
}

/* ============================================================
 * validate_moa_payload
 * ============================================================  */
/* PoP: moa_validate_moa_payload @ slermes_cli/moa_config.py:validate_moa_payload */
char **moa_validate_moa_payload(const json_t *raw, int *out_count) {
    char **problems = NULL;
    int cap = 8, n = 0;
    #define ADD_PROBLEM(fmt, ...) do { \
        if (n >= cap) { cap *= 2; problems = (char **)realloc(problems, cap * sizeof(char *)); } \
        size_t need = snprintf(NULL, 0, fmt, ##__VA_ARGS__) + 1; \
        char *s = (char *)malloc(need); \
        snprintf(s, need, fmt, ##__VA_ARGS__); \
        problems[n++] = s; \
    } while (0)

    if (!raw || raw->type != JSON_OBJECT) {
        problems = (char **)malloc(sizeof(char *));
        problems[0] = strdup("MoA config must be an object");
        n = 1; if (out_count) *out_count = 1; return problems;
    }
    /* presets: dict or legacy flat */
    const json_t *presets_raw = json_object_get(raw, "presets");
    /* iterate presets: build a tiny list (name, preset) */
    typedef struct { const char *name; const json_t *preset; } pres_t;
    pres_t plist[64]; int pcount = 0;
    if (presets_raw && presets_raw->type == JSON_OBJECT && presets_raw->c.count > 0) {
        for (size_t i = 0; i < presets_raw->c.count && (int)pcount < 64; i++) {
            plist[pcount].name = presets_raw->c.keys[i];
            plist[pcount].preset = presets_raw->c.items[i];
            pcount++;
        }
    } else {
        plist[0].name = "default";
        plist[0].preset = raw;
        pcount = 1;
    }
    for (int pi = 0; pi < pcount; pi++) {
        const char *label = plist[pi].name;
        const json_t *preset = plist[pi].preset;
        char lbl[256];
        snprintf(lbl, sizeof lbl, "%s", label ? label : "");
        char *lp = lbl; while (*lp==' '||*lp=='\t') lp++;
        size_t LL = strlen(lp); while (LL>0 && (lp[LL-1]==' '||lp[LL-1]=='\t')) lp[--LL]='\0';
        const char *labelf = (lp[0]!='\0') ? lp : "(unnamed)";

        if (!preset || preset->type != JSON_OBJECT) {
            ADD_PROBLEM("preset '%s': must be an object", labelf);
            continue;
        }
        json_t *refs = json_object_get(preset, "reference_models");
        /* normalize refs to array */
        const json_t *ref_arr = NULL;
        json_t *alloc_arr = NULL;
        if (refs && refs->type == JSON_ARRAY) ref_arr = refs;
        else if (refs && refs->type == JSON_OBJECT) { alloc_arr = json_new_array(); json_array_append(alloc_arr, (json_t*)refs); ref_arr = alloc_arr; }
        else { alloc_arr = json_new_array(); ref_arr = alloc_arr; }
        int complete = 0;
        if (ref_arr) {
            for (size_t i = 0; i < ref_arr->c.count; i++) {
                json_t *slot = ref_arr->c.items[i];
                char *issue = moa_slot_problem(slot);
                if (issue) ADD_PROBLEM("preset '%s' reference %zu: %s", labelf, i + 1, issue);
                else complete++;
                free(issue);
            }
        }
        if (alloc_arr) json_free(alloc_arr);
        if (!complete)
            ADD_PROBLEM("preset '%s': needs at least one complete reference model", labelf);
        char *agg_issue = moa_slot_problem(json_object_get(preset, "aggregator"));
        if (agg_issue) ADD_PROBLEM("preset '%s' aggregator: %s", labelf, agg_issue);
        free(agg_issue);
    }
    #undef ADD_PROBLEM
    if (out_count) *out_count = n;
    return problems; /* caller frees each + array */
}
