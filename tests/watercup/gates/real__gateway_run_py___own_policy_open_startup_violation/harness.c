/* gate: _own_policy_open_startup_violation */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_own_policy_core(int enabled, int has_envs, const char *platform_value, int dm_open, int group_open, int gw_allow_all, int allow_env_true, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_own_policy_open_startup_violation");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char op[512];
        gw_own_policy_core((json_obj_get(fx, "enabled") && json_obj_get(fx, "enabled")->type == JSON_BOOL && json_obj_get(fx, "enabled")->bool_val ? 1 : 0), (json_obj_get(fx, "has_envs") && json_obj_get(fx, "has_envs")->type == JSON_BOOL && json_obj_get(fx, "has_envs")->bool_val ? 1 : 0), (json_obj_get(fx, "platform_value") && json_obj_get(fx, "platform_value")->type == JSON_STRING ? json_obj_get(fx, "platform_value")->str_val : NULL), (json_obj_get(fx, "dm_open") && json_obj_get(fx, "dm_open")->type == JSON_BOOL && json_obj_get(fx, "dm_open")->bool_val ? 1 : 0), (json_obj_get(fx, "group_open") && json_obj_get(fx, "group_open")->type == JSON_BOOL && json_obj_get(fx, "group_open")->bool_val ? 1 : 0), (json_obj_get(fx, "gw_allow_all") && json_obj_get(fx, "gw_allow_all")->type == JSON_BOOL && json_obj_get(fx, "gw_allow_all")->bool_val ? 1 : 0), (json_obj_get(fx, "allow_env_true") && json_obj_get(fx, "allow_env_true")->type == JSON_BOOL && json_obj_get(fx, "allow_env_true")->bool_val ? 1 : 0), op, sizeof(op));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", op);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_own_policy_open_startup_violation");
    }
    return 0;
}
