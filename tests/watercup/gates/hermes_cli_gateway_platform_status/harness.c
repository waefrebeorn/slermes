/* gate: hermes_cli_gateway_platform_status
 * Wired harness: calls the value port cgw_platform_status
 * (gateway_wrappers.c) with fixture-derived catalog/badge/
 * token_var, materializing the env var like the twin.
 * The previous harness was a traced-copy ladder over a
 * fabricated argv encoding that mirrored nothing in LIVE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cgw_platform_status(const char *catalog_badge, int catalog_blocked, const char *token_var);

static void run_one(const char *arg) {
    WCUP_BEGIN("cgw_platform_status");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    const char *badge = NULL;
    int blocked = 0;
    const char *token_var = "";
    const json_t *cat = fx ? json_obj_get(fx, "catalog") : NULL;
    if (cat && cat->type == JSON_OBJECT) {
        const json_t *b = json_obj_get(cat, "badge");
        badge = (b && b->type == JSON_STRING && b->str_val) ? b->str_val : "";
        const json_t *bl = json_obj_get(cat, "blocked");
        blocked = (bl && bl->type == JSON_BOOL && bl->bool_val) ? 1 : 0;
    }
    const json_t *tv = fx ? json_obj_get(fx, "token_var") : NULL;
    if (tv && tv->type == JSON_STRING && tv->str_val) token_var = tv->str_val;
    if (token_var[0]) {
        const json_t *env = fx ? json_obj_get(fx, "env") : NULL;
        int has_env = 0;
        for (size_t k = 0; fx && k < fx->c.count; k++)
            if (strcmp(fx->c.keys[k], "env") == 0) has_env = 1;
        if (has_env && env && env->type == JSON_STRING && env->str_val)
            setenv(token_var, env->str_val, 1);
        else if (has_env)
            setenv(token_var, "", 1);
        else
            unsetenv(token_var);
    }
    char *result = cgw_platform_status(badge, blocked, token_var);
    WCUP_VALSTR(result ? result : "");
    free(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cgw_platform_status");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cgw_platform_status <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
