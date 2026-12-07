/* gate: _persist_session_runtime_lock */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_persist_session_runtime_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "persisted_lock") && json_obj_get(fx, "persisted_lock")->type == JSON_BOOL && json_obj_get(fx, "persisted_lock")->bool_val ? 1 : 0) ? "True" : ((json_obj_get(fx, "require_lock") && json_obj_get(fx, "require_lock")->type == JSON_BOOL && json_obj_get(fx, "require_lock")->bool_val ? 1 : 0) ? (((json_obj_get(fx, "has_model") && json_obj_get(fx, "has_model")->type == JSON_BOOL && json_obj_get(fx, "has_model")->bool_val ? 1 : 0) || (json_obj_get(fx, "has_provider") && json_obj_get(fx, "has_provider")->type == JSON_BOOL && json_obj_get(fx, "has_provider")->bool_val ? 1 : 0)) ? ((json_obj_get(fx, "store_present") && json_obj_get(fx, "store_present")->type == JSON_BOOL && json_obj_get(fx, "store_present")->bool_val ? 1 : 0) ? "True" : "False") : "False") : "True"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_persist_session_runtime_lock");
    }
    return 0;
}
