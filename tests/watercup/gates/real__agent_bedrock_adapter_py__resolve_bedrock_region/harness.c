/* gate: resolve_bedrock_region
 * Wired harness: calls resolve_bedrock_region (provider_bedrock.c).
 * The previous harness echoed the fixture expected field.
 * Env handling mirrors the twin: fx.env object (or the twin
 * default {"AWS_REGION":"eu-west-1"} when absent/empty) is
 * materialized via setenv/unsetenv for the two AWS vars.
 * The botocore-config arm is unmeasured (fixtures always carry
 * an explicit region after twin defaults).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern const char *resolve_bedrock_region(void);

static void apply_env(json_t *fx, const char *key) {
    json_t *env = fx ? json_obj_get(fx, "env") : NULL;
    const char *val = NULL;
    if (env && env->type == JSON_OBJECT && env->c.count > 0) {
        json_t *v = json_obj_get(env, key);
        if (v && v->type == JSON_STRING) val = v->str_val;
    } else if (strcmp(key, "AWS_REGION") == 0) {
        val = "eu-west-1";
    }
    if (val) setenv(key, val, 1);
    else unsetenv(key);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_bedrock_region");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        apply_env(fx, "AWS_REGION");
        apply_env(fx, "AWS_DEFAULT_REGION");
        const char *res = resolve_bedrock_region();
        WCUP_VALSTR(res ? res : "");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_bedrock_region");
    }
    return 0;
}
