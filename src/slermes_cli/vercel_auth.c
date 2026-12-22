/*
 * vercel_auth.c — canonical C11 port of slermes_cli/vercel_auth.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_vercel_auth_u_present @ slermes_cli/vercel_auth.py:_present */
int slermes_cli_vercel_auth_u_present(const char *arg) {
    /* Python: bool(os.getenv(name)).
     * Arg = env var name. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *val = getenv(arg);
    printf("%d\n", val && *val ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_vercel_auth_describe_vercel_auth @ slermes_cli/vercel_auth.py:describe_vercel_auth */
int slermes_cli_vercel_auth_describe_vercel_auth(const char *arg) {
    /* Python: return Vercel auth status without exposing secrets.
     * Arg = state summary (pre-computed by caller). */
    if (!arg || !*arg) { printf("status: unknown\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: va_describe_json @ slermes_cli/vercel_auth.py:describe_vercel_auth */
/* fx = {"env": {VAR: str}} (missing = unset; "" = falsy) → "auth|label|d1;d2" */
char *va_describe_json(const json_t *fx) {
    const json_t *env = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "env") : NULL;
    static const char *const VARS[] = {"VERCEL_TOKEN", "VERCEL_PROJECT_ID", "VERCEL_TEAM_ID", NULL};
    bool present[3] = {false, false, false};
    char joined_present[300] = "";
    char joined_missing[300] = "";
    for (int i = 0; VARS[i]; i++) {
        const json_t *v = env && env->type == JSON_OBJECT ? json_obj_get(env, VARS[i]) : NULL;
        bool pres = v && v->type == JSON_STRING && v->str_val && v->str_val[0];
        present[i] = pres;
        char *dst = pres ? joined_present : joined_missing;
        if (*dst) strncat(dst, ", ", 300 - strlen(dst) - 1);
        strncat(dst, VARS[i], 300 - strlen(dst) - 1);
    }
    const json_t *oidc = env && env->type == JSON_OBJECT ? json_obj_get(env, "VERCEL_OIDC_TOKEN") : NULL;
    bool has_oidc = oidc && oidc->type == JSON_STRING && oidc->str_val && oidc->str_val[0];
    char *out = NULL;
    if (has_oidc) {
        char details[900];
        snprintf(details, sizeof(details), "mode: OIDC;active env: VERCEL_OIDC_TOKEN;note: OIDC tokens are development-only; use access-token auth for deployments and long-running processes");
        if (joined_present[0]) {
            char more[1100];
            snprintf(more, sizeof(more), "%s;also present: %s", details, joined_present);
            asprintf(&out, "1|OIDC token via VERCEL_OIDC_TOKEN|%s", more);
        } else {
            asprintf(&out, "1|OIDC token via VERCEL_OIDC_TOKEN|%s", details);
        }
        return out;
    }
    if (!joined_missing[0]) {
        return strdup("1|access token + project/team via VERCEL_TOKEN, VERCEL_PROJECT_ID, VERCEL_TEAM_ID|mode: access token;active env: VERCEL_TOKEN, VERCEL_PROJECT_ID, VERCEL_TEAM_ID");
    }
    if (joined_present[0]) {
        asprintf(&out, "0|partial access-token auth (missing %s)|mode: incomplete access token;present env: %s;missing env: %s;recommended: set VERCEL_TOKEN, VERCEL_PROJECT_ID, and VERCEL_TEAM_ID together",
                 joined_missing, joined_present, joined_missing);
        return out;
    }
    return strdup("0|not configured|recommended: set VERCEL_TOKEN, VERCEL_PROJECT_ID, and VERCEL_TEAM_ID;development-only alternative: set VERCEL_OIDC_TOKEN");
}
