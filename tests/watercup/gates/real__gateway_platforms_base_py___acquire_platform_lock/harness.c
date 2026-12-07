/* gate: _acquire_platform_lock */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_acquire_core(int unusable, int acquired, int takeover_allowed, int takeover_attempted, int existing_is_dict, int takeover_pid_present, int second_acquired, int conflict_own_home, const char *scope);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_acquire_platform_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_acquire_core((json_obj_get(fx, "unusable") && json_obj_get(fx, "unusable")->type == JSON_BOOL && json_obj_get(fx, "unusable")->bool_val ? 1 : 0), (json_obj_get(fx, "acquired") && json_obj_get(fx, "acquired")->type == JSON_BOOL && json_obj_get(fx, "acquired")->bool_val ? 1 : 0), (json_obj_get(fx, "takeover_allowed") && json_obj_get(fx, "takeover_allowed")->type == JSON_BOOL && json_obj_get(fx, "takeover_allowed")->bool_val ? 1 : 0), (json_obj_get(fx, "takeover_attempted") && json_obj_get(fx, "takeover_attempted")->type == JSON_BOOL && json_obj_get(fx, "takeover_attempted")->bool_val ? 1 : 0), (json_obj_get(fx, "existing_dict") && json_obj_get(fx, "existing_dict")->type == JSON_BOOL && json_obj_get(fx, "existing_dict")->bool_val ? 1 : 0), (json_obj_get(fx, "takeover_pid") && json_obj_get(fx, "takeover_pid")->type == JSON_BOOL && json_obj_get(fx, "takeover_pid")->bool_val ? 1 : 0), (json_obj_get(fx, "second_acquired") && json_obj_get(fx, "second_acquired")->type == JSON_BOOL && json_obj_get(fx, "second_acquired")->bool_val ? 1 : 0), (json_obj_get(fx, "own_home") && json_obj_get(fx, "own_home")->type == JSON_BOOL && json_obj_get(fx, "own_home")->bool_val ? 1 : 0), (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_acquire_platform_lock");
    }
    return 0;
}
