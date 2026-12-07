/* gate: _update_runtime_status */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_update_status_core(int cleanup_only, const char *state, const char *reason, int restart, long long active_count, const char *active_work, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_update_runtime_status");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char us[1024];
        gw_update_status_core((json_obj_get(fx, "cleanup") && json_obj_get(fx, "cleanup")->type == JSON_BOOL && json_obj_get(fx, "cleanup")->bool_val ? 1 : 0), (json_obj_get(fx, "state") && json_obj_get(fx, "state")->type == JSON_STRING ? json_obj_get(fx, "state")->str_val : NULL), (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL), (json_obj_get(fx, "restart") && json_obj_get(fx, "restart")->type == JSON_BOOL && json_obj_get(fx, "restart")->bool_val ? 1 : 0),
            json_obj_get(fx, "count") && json_obj_get(fx, "count")->type == JSON_NUMBER ? (long long)json_obj_get(fx, "count")->num_val : 0,
            (json_obj_get(fx, "work") && json_obj_get(fx, "work")->type == JSON_STRING ? json_obj_get(fx, "work")->str_val : NULL), us, sizeof(us));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", us);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_update_runtime_status");
    }
    return 0;
}
