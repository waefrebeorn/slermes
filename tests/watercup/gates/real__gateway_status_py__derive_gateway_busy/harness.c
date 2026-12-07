/* gate: derive_gateway_busy */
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
        WCUP_BEGIN("derive_gateway_busy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int drainable = (json_obj_get(fx, "gateway_running") && json_obj_get(fx, "gateway_running")->type == JSON_BOOL && json_obj_get(fx, "gateway_running")->bool_val ? 1 : 0) && ((json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL) && (!strcmp((json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL), "running") || !strcmp((json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL), "degraded")));
            long long agents = (long long)(json_obj_get(fx, "active_agents") && json_obj_get(fx, "active_agents")->type == JSON_NUMBER ? json_obj_get(fx, "active_agents")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%d", (drainable && agents > 0) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("derive_gateway_busy");
    }
    return 0;
}
