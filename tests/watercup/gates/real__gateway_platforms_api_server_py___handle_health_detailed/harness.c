/* gate: _handle_health_detailed */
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
        WCUP_BEGIN("_handle_health_detailed");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%s|%s|%s", (json_obj_get(fx, "readiness_status") && json_obj_get(fx, "readiness_status")->type == JSON_STRING ? json_obj_get(fx, "readiness_status")->str_val : NULL) ? (json_obj_get(fx, "readiness_status") && json_obj_get(fx, "readiness_status")->type == JSON_STRING ? json_obj_get(fx, "readiness_status")->str_val : NULL) : "", (json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL) ? (json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL) : "none", (json_obj_get(fx, "metrics_today") && json_obj_get(fx, "metrics_today")->type == JSON_STRING ? json_obj_get(fx, "metrics_today")->str_val : NULL) ? (json_obj_get(fx, "metrics_today") && json_obj_get(fx, "metrics_today")->type == JSON_STRING ? json_obj_get(fx, "metrics_today")->str_val : NULL) : "", (json_obj_get(fx, "api_state") && json_obj_get(fx, "api_state")->type == JSON_STRING ? json_obj_get(fx, "api_state")->str_val : NULL) ? (json_obj_get(fx, "api_state") && json_obj_get(fx, "api_state")->type == JSON_STRING ? json_obj_get(fx, "api_state")->str_val : NULL) : "connected");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_health_detailed");
    }
    return 0;
}
