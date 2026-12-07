/* gate: _handle_capabilities */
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
        WCUP_BEGIN("_handle_capabilities");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%d|%s|%d|%d", (json_obj_get(fx, "model_name") && json_obj_get(fx, "model_name")->type == JSON_STRING ? json_obj_get(fx, "model_name")->str_val : NULL) ? (json_obj_get(fx, "model_name") && json_obj_get(fx, "model_name")->type == JSON_STRING ? json_obj_get(fx, "model_name")->str_val : NULL) : "", ((json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL) && *(json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL)) ? 1 : 0, (json_obj_get(fx, "idem") && json_obj_get(fx, "idem")->type == JSON_BOOL ? (json_obj_get(fx, "idem")->bool_val ? "True" : "False") : (json_obj_get(fx, "idem") && json_obj_get(fx, "idem")->type == JSON_STRING ? json_obj_get(fx, "idem")->str_val : "")), (json_obj_get(fx, "runner_authority") && json_obj_get(fx, "runner_authority")->type == JSON_BOOL && json_obj_get(fx, "runner_authority")->bool_val ? 1 : 0), (json_obj_get(fx, "cors_nonempty") && json_obj_get(fx, "cors_nonempty")->type == JSON_BOOL && json_obj_get(fx, "cors_nonempty")->bool_val ? 1 : 0));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_capabilities");
    }
    return 0;
}
