#include "slermes_json.h"
#include <stdio.h>
/*
 * relay_plugin_cutover.c — C11 port of slermes_cli/relay_plugin_cutover.py
 *
 * Shared migration guards for Slermes' native NeMo Relay ownership: detect
 * removed Relay plugin identities in config values and non-empty legacy
 * Relay exporter env vars.
 */
#define _POSIX_C_SOURCE 200809L

#include "relay_plugin_cutover.h"
#include <stdlib.h>
#include <string.h>

static const char *const LEGACY_RELAY_PLUGIN_KEYS[] = {
    "nemo_relay", "observability/nemo_relay", NULL,
};

static const char *const LEGACY_RELAY_EXPORT_ENV_VARS[] = {
    "SLERMES_NEMO_RELAY_ATOF_ENABLED",
    "SLERMES_NEMO_RELAY_ATOF_OUTPUT_DIRECTORY",
    "SLERMES_NEMO_RELAY_ATOF_FILENAME",
    "SLERMES_NEMO_RELAY_ATOF_MODE",
    "SLERMES_NEMO_RELAY_ATIF_ENABLED",
    "SLERMES_NEMO_RELAY_ATIF_OUTPUT_DIRECTORY",
    "SLERMES_NEMO_RELAY_ATIF_FILENAME_TEMPLATE",
    "SLERMES_NEMO_RELAY_ATIF_AGENT_NAME",
    "SLERMES_NEMO_RELAY_ATIF_AGENT_VERSION",
    "SLERMES_NEMO_RELAY_ATIF_EXPORT_TIMEOUT_S",
    "SLERMES_NEMO_RELAY_ATIF_MODEL_NAME",
    "SLERMES_NEMO_RELAY_ATIF_SUBAGENT_EXPORT_MODE",
    NULL,
};

/* PoP: legacy_relay_plugin_keys @slermes_cli/relay_plugin_cutover.py:legacy_relay_plugin_keys */
char **cutover_legacy_relay_plugin_keys(const char *const *values, size_t n,
                                        size_t *out_n)
{
    if (out_n) *out_n = 0;
    if (!values) return NULL; /* not a list/tuple/set → () */
    /* collect matching values into a set (dedupe) then sort */
    char **found = NULL;
    size_t fn = 0;
    for (size_t i = 0; i < n; i++) {
        const char *value = values[i];
        if (!value) continue; /* isinstance(value, str) guard */
        int legacy = 0, dup = 0;
        for (size_t k = 0; LEGACY_RELAY_PLUGIN_KEYS[k]; k++)
            if (strcmp(value, LEGACY_RELAY_PLUGIN_KEYS[k]) == 0)
                { legacy = 1; break; }
        if (!legacy) continue;
        for (size_t j = 0; j < fn; j++)
            if (strcmp(found[j], value) == 0) { dup = 1; break; }
        if (dup) continue;
        char **nf = realloc(found, (fn + 1) * sizeof(char *));
        if (!nf) break;
        found = nf;
        found[fn] = strdup(value);
        if (found[fn]) fn++;
    }
    for (size_t i = 0; i + 1 < fn; i++)          /* sorted(...) */
        for (size_t j = i + 1; j < fn; j++)
            if (strcmp(found[i], found[j]) > 0) {
                char *tmp = found[i]; found[i] = found[j]; found[j] = tmp;
            }
    if (out_n) *out_n = fn;
    return found;
}

/* PoP: configured_legacy_relay_env_vars @slermes_cli/relay_plugin_cutover.py:configured_legacy_relay_env_vars */
char **cutover_configured_legacy_relay_env_vars(
    const char *const *env_names, const char *const *env_vals, size_t n,
    size_t *out_n)
{
    if (out_n) *out_n = 0;
    if (!env_names || !env_vals) return NULL; /* env is None → () */
    char **found = NULL;
    size_t fn = 0;
    for (size_t i = 0; i < n; i++) {
        const char *name = env_names[i];
        if (!name) continue;
        int legacy = 0;
        for (size_t k = 0; LEGACY_RELAY_EXPORT_ENV_VARS[k]; k++)
            if (strcmp(name, LEGACY_RELAY_EXPORT_ENV_VARS[k]) == 0)
                { legacy = 1; break; }
        if (!legacy) continue;
        const char *value = env_vals[i];
        /* None or whitespace-only values do not count as configured. */
        int configured = 0;
        if (value) {
            const char *p = value;
            while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
                p++;
            configured = *p != '\0';
        }
        if (!configured) continue;
        int dup = 0;
        for (size_t j = 0; j < fn; j++)
            if (strcmp(found[j], name) == 0) { dup = 1; break; }
        if (dup) continue;
        char **nf = realloc(found, (fn + 1) * sizeof(char *));
        if (!nf) break;
        found = nf;
        found[fn] = strdup(name);
        if (found[fn]) fn++;
    }
    for (size_t i = 0; i + 1 < fn; i++)          /* sorted(...) */
        for (size_t j = i + 1; j < fn; j++)
            if (strcmp(found[i], found[j]) > 0) {
                char *tmp = found[i]; found[i] = found[j]; found[j] = tmp;
            }
    if (out_n) *out_n = fn;
    return found;
}

/* ── Fixture-shaped relay-cutover ports (batch 36) ─────────────────── */

static int rpc36_cmp(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* PoP: rpc36_configured_legacy_env_json @ slermes_cli/relay_plugin_cutover.py:configured_legacy_relay_env_vars */
/* fx = {"legacy": [str], "env": {...}|null} → sorted csv */
char *rpc36_configured_legacy_env_json(const json_t *fx) {
    const json_t *env = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env") : NULL;
    if (!env || env->type == JSON_NULL) return strdup("");
    const json_t *legacy = fx ? json_obj_get(fx, "legacy") : NULL;
    const char *names[256];
    size_t n = 0;
    if (legacy && legacy->type == JSON_ARRAY) {
        for (size_t i = 0; i < legacy->c.count && n < 256; i++) {
            const json_t *t = legacy->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            const json_t *v = json_obj_get(env, t->str_val);
            if (!v || v->type == JSON_NULL) continue;
            /* str(v).strip() non-empty */
            char buf[256];
            if (v->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", v->str_val ? v->str_val : "");
            else if (v->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%lld", (long long)v->num_val);
            else if (v->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", v->bool_val ? "True" : "False");
            else continue;
            const char *q = buf;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            if (!*q) continue;
            names[n++] = t->str_val;
        }
    }
    qsort(names, n, sizeof(names[0]), rpc36_cmp);
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (size_t i = 0; i < n; i++) {
        size_t l = strlen(names[i]);
        if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = ',';
        memcpy(out + len, names[i], l);
        len += l;
        out[len] = '\0';
    }
    return out;
}

/* PoP: rpc36_legacy_plugin_keys_json @ slermes_cli/relay_plugin_cutover.py:legacy_relay_plugin_keys */
/* fx = {"legacy_keys": [str], "values": [str]} → sorted csv */
char *rpc36_legacy_plugin_keys_json(const json_t *fx) {
    const json_t *vals = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "values") : NULL;
    const json_t *legacy = fx ? json_obj_get(fx, "legacy_keys") : NULL;
    const char *names[256];
    size_t n = 0;
    if (vals && vals->type == JSON_ARRAY && legacy && legacy->type == JSON_ARRAY) {
        for (size_t i = 0; i < vals->c.count && n < 256; i++) {
            const json_t *t = vals->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            bool in = false;
            for (size_t j = 0; j < legacy->c.count; j++) {
                const json_t *k = legacy->c.items[j];
                if (k && k->type == JSON_STRING && k->str_val &&
                    strcmp(k->str_val, t->str_val) == 0) in = true;
            }
            if (!in) continue;
            bool dup = false;
            for (size_t j = 0; j < n; j++)
                if (strcmp(names[j], t->str_val) == 0) dup = true;
            if (!dup) names[n++] = t->str_val;
        }
    }
    qsort(names, n, sizeof(names[0]), rpc36_cmp);
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (size_t i = 0; i < n; i++) {
        size_t l = strlen(names[i]);
        if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = ',';
        memcpy(out + len, names[i], l);
        len += l;
        out[len] = '\0';
    }
    return out;
}
