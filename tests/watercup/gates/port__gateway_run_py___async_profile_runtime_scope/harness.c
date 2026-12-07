/* gate: _async_profile_runtime_scope */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_runtime_scope_core(int hydrate, int has_secrets, int has_terminal, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_async_profile_runtime_scope");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rs[512];
        gw_runtime_scope_core((json_obj_get(fx, "hydrate") && json_obj_get(fx, "hydrate")->type == JSON_BOOL && json_obj_get(fx, "hydrate")->bool_val ? 1 : 0),
            json_obj_get(fx, "secrets") && json_obj_get(fx, "secrets")->type != JSON_NULL ? 1 : 0,
            json_obj_get(fx, "terminal") && json_obj_get(fx, "terminal")->type != JSON_NULL ? 1 : 0,
            rs, sizeof(rs));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rs);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_async_profile_runtime_scope");
    }
    return 0;
}
