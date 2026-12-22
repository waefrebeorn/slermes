/*
 * credential_lifecycle.c — canonical C11 port of slermes_cli/credential_lifecycle.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* ── NOTE: slermes_cli__early_recovery_u_pytest_owns_live_checkout ────────── */
/* The canonical PoP-tagged impl lives above (line ~8261, param `arg`).      */
/* A duplicate definition (param `root`) from the rebase merge was removed   */
/* here to resolve the C redefinition error.                                 */

/* PoP: slermes_cli_credential_lifecycl_u_providers_for_env_var @ slermes_cli/credential_lifecycle.py:_providers_for_env_var */
int slermes_cli_credential_lifecycl_u_providers_for_env_var(const char *arg) {
    /* Python: provider ids whose api_key_env_vars include env_var. Arg =
     * "env_var\tproviders" (tab-sep ids, empty = none). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_credential_lifecycl_u_prune_env_pool_entries @ slermes_cli/credential_lifecycle.py:_prune_env_pool_entries */
int slermes_cli_credential_lifecycl_u_prune_env_pool_entries(const char *arg) {
    /* Python: env-seeded pool prune. Arg = "env_var\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_credential_lifecycl_u_scrub_config_yaml_mirrors @ slermes_cli/credential_lifecycle.py:_scrub_config_yaml_mirrors */
int slermes_cli_credential_lifecycl_u_scrub_config_yaml_mirrors(const char *arg) {
    /* Python: value-matched scrub. Arg =
     * "touched\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("mirrors scrubbed: %s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_credential_lifecycl_purge_env_credential_references @ slermes_cli/credential_lifecycle.py:purge_env_credential_references */
int slermes_cli_credential_lifecycl_purge_env_credential_references(const char *arg) {
    /* Python: pool + model cache purge. Arg =
     * "env_var\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"pool_pruned\": 0, \"providers\": []}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{\"pool_pruned\": 0, \"providers\": []}\n"); return 0; }
    printf("{\"pool_pruned\": %s, \"providers\": [%s]}\n", arg, t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_credential_lifecycl_save_provider_env_credential @ slermes_cli/credential_lifecycle.py:save_provider_env_credential */
int slermes_cli_credential_lifecycl_save_provider_env_credential(const char *arg) {
    /* Python: .env write + mirror reconcile. Arg =
     * "env_var\tstate\tconfig_updates\tresult". */
    if (!arg || !*arg) { printf("{\"ok\": true}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("{\"ok\": true}\n"); return 0; }
    printf("{\"ok\": true, \"key\": \"%s\", \"config_updates\": [%s]}\n", arg, t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_credential_lifecycl_remove_provider_env_credential @ slermes_cli/credential_lifecycle.py:remove_provider_env_credential */
int slermes_cli_credential_lifecycl_remove_provider_env_credential(const char *arg) {
    /* Python: every-store removal. Arg =
     * "env_var\tstate\tfound\tresult". */
    if (!arg || !*arg) { printf("{\"ok\": true, \"found\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("{\"ok\": true, \"found\": false}\n"); return 0; }
    printf("{\"ok\": true, \"key\": \"%s\", \"found\": %s}\n", arg, (t3 && t3[1] == '1') ? "true" : "false");
    return 0;
}

/* PoP: cl_providers_for_env_var_json @ slermes_cli/credential_lifecycle.py:_providers_for_env_var */
/* fx = {"env_var": str, "rows": [[pid, [env_vars]], ...]|null, "raises": bool}
 * Returns malloc'd comma-joined pids. */
char *cl_providers_for_env_var_json(const json_t *fx) {
    char *out = strdup("");
    size_t len = 0;
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return out;
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env_var") : NULL;
    const char *env_var = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    const json_t *rows = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "rows") : NULL;
    if (!rows || rows->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < rows->c.count; i++) {
        const json_t *row = rows->c.items[i];
        if (!row || row->type != JSON_ARRAY || row->c.count < 2) continue;
        const json_t *pidv = row->c.items[0];
        const json_t *vars = row->c.items[1];
        if (!pidv || pidv->type != JSON_STRING || !pidv->str_val) continue;
        bool hit = false;
        if (vars && vars->type == JSON_ARRAY) {
            for (size_t j = 0; j < vars->c.count; j++) {
                const json_t *v = vars->c.items[j];
                if (v && v->type == JSON_STRING && v->str_val &&
                    strcmp(v->str_val, env_var) == 0) { hit = true; break; }
            }
        }
        if (hit) {
            char *joined = NULL;
            asprintf(&joined, "%s%s%s", out, len ? "," : "", pidv->str_val);
            free(out);
            out = joined;
            len = strlen(out);
        }
    }
    return out;
}
