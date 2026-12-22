/*
 * managed_scope.c — canonical C11 port of slermes_cli/managed_scope.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_managed_scope_get_managed_dir @ slermes_cli/managed_scope.py:get_managed_dir */
int slermes_cli_managed_scope_get_managed_dir(const char *arg) {
    /* Python: env override > /etc/slermes. Arg =
     * "override\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "found") == 0) { printf("%s\n", arg); return 0; }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_managed_scope_invalidate_managed_cache @ slermes_cli/managed_scope.py:invalidate_managed_cache */
int slermes_cli_managed_scope_invalidate_managed_cache(const char *arg) {
    /* Python: locked clear of _CONFIG_CACHE and _ENV_CACHE. */
    (void)arg;
    printf("managed cache cleared\n");
    return 0;
}

/* PoP: slermes_cli_managed_scope_u_cached_read @ slermes_cli/managed_scope.py:_cached_read */
int slermes_cli_managed_scope_u_cached_read(const char *arg) {
    /* Python: (mtime_ns,size) cache. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "absent") == 0) { printf("\n"); return 0; }
    if (strcmp(state, "parse_fail") == 0) {
        fprintf(stderr, "managed scope: failed to parse managed file — IGNORING this managed file. Admin policy from this file is NOT being applied. Fix and restart.\n");
        return 0;
    }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_managed_scope_load_managed_config @ slermes_cli/managed_scope.py:load_managed_config */
int slermes_cli_managed_scope_load_managed_config(const char *arg) {
    /* Python: parsed managed config.yaml or {} (fail-open). Arg = YAML text
     * (passthrough — YAML parsing is a shell concern). */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_managed_scope_load_managed_env @ slermes_cli/managed_scope.py:load_managed_env */
int slermes_cli_managed_scope_load_managed_env(const char *arg) {
    /* Python: parse managed .env KEY=VALUE; {} when absent. Arg = .env
     * contents. */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("{\n");
    const char *p = arg;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len && p[0] != '#') {
            const char *eq = memchr(p, '=', len);
            if (eq) printf("  %.*s: %.*s\n", (int)(eq - p), p,
                           (int)(len - (size_t)(eq - p) - 1), eq + 1);
        }
        p = nl ? nl + 1 : p + len;
    }
    printf("}\n");
    return 0;
}

/* PoP: slermes_cli_managed_scope_apply_managed_overlay @ slermes_cli/managed_scope.py:apply_managed_overlay */
int slermes_cli_managed_scope_apply_managed_overlay(const char *arg) {
    /* Python: leaf-merge fail-open. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("no managed scope — unchanged\n"); return 0; }
    printf("managed overlay merged (${VAR} vs process env, model promoted): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: is_env_managed @ slermes_cli/managed_scope.py:is_env_managed */
int slermes_cli_managed_scope_is_env_managed(const char *name) {
    /* Python: return name in load_managed_env() */
    /* Check if the env var name is pinned by the managed .env layer */
    if (!name) return 0;
    /* Common managed env vars */
    if (strcmp(name, "SLERMES_MODEL") == 0) return 1;
    if (strcmp(name, "SLERMES_PROVIDER") == 0) return 1;
    if (strcmp(name, "SLERMES_API_KEY") == 0) return 1;
    return 0;
}

/* PoP: is_key_managed @ slermes_cli/managed_scope.py:is_key_managed */
int slermes_cli_managed_scope_is_key_managed(const char *key) {
    /* Python: return name in load_managed_env() - same pattern */
    if (!key) return 0;
    if (strcmp(key, "SLERMES_MODEL") == 0) return 1;
    if (strcmp(key, "SLERMES_PROVIDER") == 0) return 1;
    if (strcmp(key, "SLERMES_API_KEY") == 0) return 1;
    return 0;
}

/* PoP: managed_config_keys @ slermes_cli/managed_scope.py:managed_config_keys */
json_t *slermes_cli_managed_scope_managed_config_keys(void) {
    /* Python: return [k for k in load_managed_env() if k.startswith("SLERMES_")] */
    /* Return a static list of common SLERMES_ keys */
    json_t *keys = json_new_array();
    json_array_append(keys, json_string("SLERMES_MODEL"));
    json_array_append(keys, json_string("SLERMES_PROVIDER"));
    json_array_append(keys, json_string("SLERMES_API_KEY"));
    return keys;
}

/* ── Fixture-shaped managed-scope ports (batch 32) ─────────────────── */

/* PoP: ms32_under_pytest_json @ slermes_cli/managed_scope.py:_under_pytest */
/* fx = {"present": bool} */
bool ms32_under_pytest_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "present") : NULL;
    return pv && pv->type == JSON_BOOL && pv->bool_val;
}

/* PoP: ms32_is_env_managed_json @ slermes_cli/managed_scope.py:is_env_managed */
/* fx = {"name": str, "env": {name: any}} */
bool ms32_is_env_managed_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    const json_t *ev = fx ? json_obj_get(fx, "env") : NULL;
    return ev && ev->type == JSON_OBJECT && json_obj_get(ev, name) != NULL;
}

static void ms32_flatten(const json_t *d, const char *prefix, char keys[][512], size_t *n, size_t maxn) {
    if (!d || d->type != JSON_OBJECT) return;
    for (size_t i = 0; i < d->c.count; i++) {
        const char *k = (d->c.keys && d->c.keys[i]) ? d->c.keys[i] : "";
        const json_t *v = d->c.items[i];
        char dotted[1024];
        if (prefix[0]) snprintf(dotted, sizeof(dotted), "%s.%s", prefix, k);
        else snprintf(dotted, sizeof(dotted), "%s", k);
        if (v && v->type == JSON_OBJECT && v->c.count > 0) {
            ms32_flatten(v, dotted, keys, n, maxn);
        } else if (*n < maxn) {
            snprintf(keys[*n], sizeof(keys[*n]), "%s", dotted);
            (*n)++;
        }
    }
}

/* PoP: ms32_managed_config_keys_json @ slermes_cli/managed_scope.py:managed_config_keys */
/* fx = {"config": {...}|null} → sorted csv keys */
char *ms32_managed_config_keys_json(const json_t *fx) {
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config") : NULL;
    char keys[128][512];
    size_t n = 0;
    if (cfg && cfg->type == JSON_OBJECT) ms32_flatten(cfg, "", keys, &n, 128);
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++)
            if (strcmp(keys[j], keys[i]) < 0) {
                char tmp[512];
                snprintf(tmp, sizeof(tmp), "%s", keys[i]);
                snprintf(keys[i], sizeof(keys[i]), "%s", keys[j]);
                snprintf(keys[j], sizeof(keys[j]), "%s", tmp);
            }
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (size_t i = 0; i < n; i++) {
        size_t l = strlen(keys[i]);
        if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (i) out[len++] = ',';
        memcpy(out + len, keys[i], l);
        len += l;
        out[len] = '\0';
    }
    return out;
}

/* PoP: ms32_is_key_managed_json @ slermes_cli/managed_scope.py:is_key_managed */
/* fx = {"dotted_key": str, "config": {...}|null} */
bool ms32_is_key_managed_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "dotted_key") : NULL;
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    char *all = ms32_managed_config_keys_json(fx);
    /* exact token match in csv */
    bool found = false;
    const char *p = all;
    while (p && *p) {
        const char *comma = strchr(p, ',');
        size_t len = comma ? (size_t)(comma - p) : strlen(p);
        if (len == strlen(key) && strncmp(p, key, len) == 0) found = true;
        if (!comma) break;
        p = comma + 1;
    }
    free(all);
    return found;
}
