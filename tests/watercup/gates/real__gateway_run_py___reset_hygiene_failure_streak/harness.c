/* gate: _reset_hygiene_failure_streak */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_reset_streak_core(int has_state, int state_raises, int has_store, int store_raises, const char *session_key, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reset_hygiene_failure_streak");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rs[512];
        gw_reset_streak_core(
            json_obj_get(fx, "has_state") && json_obj_get(fx, "has_state")->type == JSON_BOOL && json_obj_get(fx, "has_state")->bool_val ? 1 : 0,
            json_obj_get(fx, "state_raises") && json_obj_get(fx, "state_raises")->type == JSON_BOOL && json_obj_get(fx, "state_raises")->bool_val ? 1 : 0,
            json_obj_get(fx, "has_store") && json_obj_get(fx, "has_store")->type == JSON_BOOL && json_obj_get(fx, "has_store")->bool_val ? 1 : 0,
            json_obj_get(fx, "store_raises") && json_obj_get(fx, "store_raises")->type == JSON_BOOL && json_obj_get(fx, "store_raises")->bool_val ? 1 : 0,
            json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : "",
            rs, sizeof(rs));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rs);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reset_hygiene_failure_streak");
    }
    return 0;
}
