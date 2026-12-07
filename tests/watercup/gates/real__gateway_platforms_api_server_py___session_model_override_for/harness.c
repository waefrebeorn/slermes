/* gate: _session_model_override_for */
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
        WCUP_BEGIN("_session_model_override_for");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (!(json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL) || !*(json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL) || !(json_obj_get(fx, "runner_present") && json_obj_get(fx, "runner_present")->type == JSON_BOOL && json_obj_get(fx, "runner_present")->bool_val ? 1 : 0)) ? "none" : ((json_obj_get(fx, "override_pack") && json_obj_get(fx, "override_pack")->type == JSON_STRING ? json_obj_get(fx, "override_pack")->str_val : NULL) ? (json_obj_get(fx, "override_pack") && json_obj_get(fx, "override_pack")->type == JSON_STRING ? json_obj_get(fx, "override_pack")->str_val : NULL) : "none"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_model_override_for");
    }
    return 0;
}
