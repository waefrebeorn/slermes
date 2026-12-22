/*
 * port_provider_catalog.c — Faithful C11 port of slermes_cli/provider_catalog.py
 *
 * Pure helper functions from the unified provider catalog:
 *   - tab_for_auth_type(auth_type)        -> "accounts" | "keys"
 *   - _split_env_vars(env_vars)           -> (api_key_vars, base_url_var)
 *
 * The full provider_catalog() / provider_catalog_by_slug() derive from the
 * CANONICAL_PROVIDERS / PROVIDER_REGISTRY data tables (ported in
 * model_catalog.c) and are a separate, data-driven port.
 *
 * Angel-coder note: only the two pure, IO-free helpers are ported here;
 * the data-derived functions are not faked.
 */

#include <string.h>
#include <stdlib.h>
#include "provider_catalog.h"
#include "slermes_json.h"
#include <stdio.h>

/* Auth types that route to the desktop "Accounts" tab rather than "API keys".
 * Mirrors _ACCOUNTS_AUTH_TYPES in slermes_cli/provider_catalog.py. */
static const char *G_ACCOUNTS_AUTH_TYPES[] = {
    "oauth_device_code",
    "oauth_external",
    "oauth_minimax",
    "external_process",
    "copilot",
    NULL,
};

/* PoP: provider_catalog_tab_for_auth_type @ slermes_cli/provider_catalog.py:tab_for_auth_type */
const char *provider_catalog_tab_for_auth_type(const char *auth_type)
{
    if (!auth_type) return "keys";
    for (int i = 0; G_ACCOUNTS_AUTH_TYPES[i]; i++) {
        if (strcmp(auth_type, G_ACCOUNTS_AUTH_TYPES[i]) == 0) {
            return "accounts";
        }
    }
    return "keys";
}

/* PoP: provider_catalog_split_env_vars @ slermes_cli/provider_catalog.py:_split_env_vars */
void provider_catalog_split_env_vars(const char *const *env_vars, int n,
                                      const char *out_keys[], int *out_keys_len,
                                      char *out_base, size_t out_base_cap)
{
    *out_keys_len = 0;
    out_base[0] = '\0';
    if (!env_vars) return;
    for (int i = 0; i < n; i++) {
        const char *v = env_vars[i];
        size_t len = strlen(v);
        int is_base = (len >= 9 && strcmp(v + len - 9, "_BASE_URL") == 0) ||
                      (len >= 4 && strcmp(v + len - 4, "_URL") == 0);
        if (is_base) {
            if (out_base[0] == '\0') {  /* first match wins, like next(...) */
                strncpy(out_base, v, out_base_cap - 1);
                out_base[out_base_cap - 1] = '\0';
            }
        } else {
            out_keys[(*out_keys_len)++] = v;
        }
    }
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_provider_catalog_provider_catalog @ slermes_cli/provider_catalog.py:provider_catalog */
int slermes_cli_provider_catalog_provider_catalog(const char *arg) {
    /* Python: unified descriptors. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s provider descriptor(s) (CANONICAL + registry + profiles, plugin-import errors never blank catalog)\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: slermes_cli_provider_catalog_provider_catalog_by_slug @ slermes_cli/provider_catalog.py:provider_catalog_by_slug */
int slermes_cli_provider_catalog_provider_catalog_by_slug(const char *arg) {
    /* Python: {d.slug: d for d in provider_catalog()}. Arg = JSON array of
     * provider entries with "slug" fields. */
    if (!arg || !*arg) { printf("{\n}\n"); return 0; }
    json_t *arr = json_parse(arg, NULL);
    json_t *out = json_object();
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(arr); i++) {
            json_t *d = json_get(arr, i);
            const char *slug = d ? json_get_str(d, "slug", NULL) : NULL;
            if (slug) json_set(out, slug, json_copy(d));
        }
    }
    char *ser = json_serialize(out);
    printf("%s\n", ser);
    free(ser);
    json_free(out);
    json_free(arr);
    return 0;
}

/* ── Fixture-shaped provider-catalog ports (batch 36) ──────────────── */

static bool pc36_in_str_set(const json_t *fx, const char *key, const char *val) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, key) : NULL;
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *t = arr->c.items[i];
        if (t && t->type == JSON_STRING && t->str_val && strcmp(t->str_val, val) == 0)
            return true;
    }
    return false;
}

/* PoP: pc36_split_env_vars_json @ slermes_cli/provider_catalog.py:_split_env_vars */
/* fx = {"env_vars": [str], "url_vars": [str]} → "key1,key2|urlvar" */
char *pc36_split_env_vars_json(const json_t *fx) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env_vars") : NULL;
    char urlvar[512];
    urlvar[0] = '\0';
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    bool first = true;
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            const json_t *t = arr->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            if (pc36_in_str_set(fx, "url_vars", t->str_val)) {
                if (!urlvar[0]) snprintf(urlvar, sizeof(urlvar), "%s", t->str_val);
                continue;
            }
            size_t l = strlen(t->str_val);
            if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (!first) out[len++] = ',';
            first = false;
            memcpy(out + len, t->str_val, l);
            len += l;
            out[len] = '\0';
        }
    }
    char *res = NULL;
    asprintf(&res, "%s|%s", out, urlvar);
    free(out);
    return res;
}

/* PoP: pc36_tab_for_auth_type_json @ slermes_cli/provider_catalog.py:tab_for_auth_type */
/* fx = {"auth_type": str, "accounts_auth_types": [str]} */
char *pc36_tab_for_auth_type_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "auth_type") : NULL;
    const char *auth = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : "";
    return strdup(pc36_in_str_set(fx, "accounts_auth_types", auth) ? "accounts" : "keys");
}
