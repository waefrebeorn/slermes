/* model_retirement.c — port of slermes_cli/model_retirement.py.
 *
 * The table is the substance: the ChatGPT Codex backend answers HTTP 400 "not supported when using Codex with a ChatGPT
 * account" for these ids, so every request from a config naming one fails until the user picks another model -- and the
 * user cannot ask the model what went wrong. Hence a static table plus a notice built without the network.
 */
#include "model_retirement.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const mret_t MRET_TABLE[] = {
    {"openai-codex", "gpt-5.5", "2026-10-14", "gpt-6.1-sol, or gpt-6-luna on Free/Go plans",
     MRET_CODEX_SCOPE, MRET_CODEX_URL},
    {"openai-codex", "gpt-5.3-codex-spark", "2026-09-14", "", MRET_CODEX_SCOPE, MRET_CODEX_URL},
    {"openai-codex", "gpt-5.4", "2026-08-31", "gpt-6-sol", MRET_CODEX_SCOPE, MRET_CODEX_URL},
    {"openai-codex", "gpt-5.4-mini", "2026-08-31", "gpt-6-luna", MRET_CODEX_SCOPE, MRET_CODEX_URL},
};

const mret_t *mret_table(size_t *n) {
    if (n) *n = sizeof(MRET_TABLE) / sizeof(*MRET_TABLE);
    return MRET_TABLE;
}

static char *mret_strip_lower(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s), a = 0, b = n;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    char *d = (char *)malloc(b - a + 1);
    if (!d) return NULL;
    for (size_t i = a; i < b; i++) d[i - a] = (char)tolower((unsigned char)s[i]);
    d[b - a] = '\0';
    return d;
}

/* wire.strip().lower().removesuffix("-900k") -- the Slermes-only picker suffix */
static void mret_drop_suffix(char *s) {
    size_t n = strlen(s);
    if (n >= 5 && strcmp(s + n - 5, "-900k") == 0) s[n - 5] = '\0';
}

const mret_t *mret_model_retirement(const char *provider, const char *model, const mret_io_t *io) {
    const char *canonical = (io && io->normalize_provider) ? io->normalize_provider(provider ? provider : "") : NULL;
    const char *wire = (io && io->normalize_model_for_provider)
                           ? io->normalize_model_for_provider(model ? model : "", canonical ? canonical : "")
                           : NULL;
    char *key = mret_strip_lower(wire);
    if (!key) return NULL;
    mret_drop_suffix(key);
    const mret_t *hit = NULL;
    size_t n = 0;
    const mret_t *t = mret_table(&n);
    for (size_t i = 0; i < n; i++) {
        if (strcmp(t[i].provider, canonical ? canonical : "") == 0 && strcmp(t[i].model, key) == 0) { hit = &t[i]; break; }
    }
    free(key);
    return hit;
}

/* str(value or "") for the plain scalars the config holds. */
static char *mret_str_or_empty(const json_t *v) {
    char buf[64];
    if (!v) return calloc(1, 1);
    if (v->type == JSON_STRING) {
        size_t n = strlen(v->str_val ? v->str_val : "");
        char *d = (char *)malloc(n + 1);
        if (d) memcpy(d, v->str_val ? v->str_val : "", n + 1);
        return d;
    }
    if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "True" : "False";
        char *d = (char *)malloc(strlen(s) + 1);
        if (d) memcpy(d, s, strlen(s) + 1);
        return d;
    }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
        else snprintf(buf, sizeof(buf), "%g", d);
        size_t n = strlen(buf);
        char *o = (char *)malloc(n + 1);
        if (o) memcpy(o, buf, n + 1);
        return o;
    }
    return calloc(1, 1);
}

static int mret_truthy(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0];
        case JSON_ARRAY: return json_len(v) > 0;
        case JSON_OBJECT: return json_object_size(v) > 0;
        default: return 1;
    }
}

static json_t *mret_to_json(const mret_t *r) {
    json_t *o = json_object();
    json_set(o, "provider", json_string(r->provider));
    json_set(o, "model", json_string(r->model));
    json_set(o, "retired_on", json_string(r->retired_on));
    json_set(o, "replacement", json_string(r->replacement));
    json_set(o, "scope", json_string(r->scope));
    json_set(o, "source_url", json_string(r->source_url));
    return o;
}

json_t *mret_find_retired_primary_model(const json_t *config, const mret_io_t *io) {
    if (!config || config->type != JSON_OBJECT) return NULL;      /* isinstance(config, dict) */
    json_t *model_cfg = json_obj_get(config, "model");
    if (!model_cfg || model_cfg->type != JSON_OBJECT) return NULL;
    const char *key = mret_truthy(json_obj_get(model_cfg, "default")) ? "default" : "model";
    char *configured_raw = mret_str_or_empty(json_obj_get(model_cfg, key));
    char *configured = configured_raw;
    while (*configured && isspace((unsigned char)*configured)) configured++;
    size_t cl = strlen(configured);
    while (cl && isspace((unsigned char)configured[cl - 1])) configured[--cl] = '\0';
    char *prov_raw = mret_str_or_empty(json_obj_get(model_cfg, "provider"));
    const mret_t *r = mret_model_retirement(prov_raw, configured, io);
    json_t *issue = NULL;
    if (r) {
        issue = json_object();
        char path[32];
        snprintf(path, sizeof(path), "model.%s", key);
        json_set(issue, "config_path", json_string(path));
        json_set(issue, "configured_model", json_string(configured));
        json_set(issue, "retirement", mret_to_json(r));
    }
    free(configured_raw);
    free(prov_raw);
    return issue;
}

static const char *const MRET_MONTHS[] = {"January", "February", "March", "April", "May", "June", "July",
                                          "August", "September", "October", "November", "December"};

/* f"{r.retired_on:%B} {r.retired_on.day}, {r.retired_on.year}" */
static void mret_when(const char *iso, char *out, size_t cap) {
    out[0] = '\0';
    int y = 0, m = 0, d = 0;
    if (!iso || sscanf(iso, "%d-%d-%d", &y, &m, &d) != 3) return;
    const char *mon = (m >= 1 && m <= 12) ? MRET_MONTHS[m - 1] : "";
    snprintf(out, cap, "%s %d, %d", mon, d, y);
}

char *mret_format_retirement_notice(const char *provider, const char *configured_model, const mret_t *r) {
    if (!r) return NULL;
    char when[64];
    mret_when(r->retired_on, when, sizeof(when));
    char suggestion[512];
    suggestion[0] = '\0';
    if (r->replacement && r->replacement[0])
        snprintf(suggestion, sizeof(suggestion), " (suggested: %s)", r->replacement);
    size_t cap = strlen(r->provider) + strlen(configured_model ? configured_model : "") + strlen(when) +
                 strlen(r->scope) + strlen(suggestion) + strlen(r->source_url) + 256;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    snprintf(out, cap,
             "Your configured model %s/%s was retired on %s (%s), so every request fails with HTTP 400. "
             "Run `slermes model` to pick another model%s. Details: %s",
             r->provider, configured_model ? configured_model : "", when, r->scope, suggestion, r->source_url);
    return out;
}
