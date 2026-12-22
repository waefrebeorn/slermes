/* gate: resolve_aws_auth_env_var
 * Wired harness: calls resolve_aws_auth_env_var (provider_bedrock.c).
 * The previous harness echoed the fixture expected field.
 * Per-case env materialization mirrors the twin env dict
 * (absent env -> all six chain vars unset). NULL renders "None"
 * like the twin; the boto3-chain fallback is seam-disabled in
 * the twin and unimplemented in C (both yield the env arm only).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern const char *resolve_aws_auth_env_var(void);

static const char *const k_vars[] = {
    "AWS_BEARER_TOKEN_BEDROCK", "AWS_ACCESS_KEY_ID", "AWS_SECRET_ACCESS_KEY",
    "AWS_PROFILE", "AWS_CONTAINER_CREDENTIALS_RELATIVE_URI",
    "AWS_WEB_IDENTITY_TOKEN_FILE", NULL
};

static void apply_env(json_t *fx) {
    json_t *env = fx ? json_obj_get(fx, "env") : NULL;
    for (int i = 0; k_vars[i]; i++) {
        json_t *v = (env && env->type == JSON_OBJECT) ? json_obj_get(env, k_vars[i]) : NULL;
        if (v && v->type == JSON_STRING && v->str_val) setenv(k_vars[i], v->str_val, 1);
        else unsetenv(k_vars[i]);
    }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_aws_auth_env_var");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        apply_env(fx);
        const char *res = resolve_aws_auth_env_var();
        WCUP_VALSTR(res ? res : "None");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_aws_auth_env_var");
    }
    return 0;
}
