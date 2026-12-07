/* gate: _runtime_lock_error */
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
        WCUP_BEGIN("_runtime_lock_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            int req_lock = (json_obj_get(fx, "require_lock") && json_obj_get(fx, "require_lock")->type == JSON_BOOL && json_obj_get(fx, "require_lock")->bool_val ? 1 : 0);
            const char *model = (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL);
            const char *provider = (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL);
            const char *route = (json_obj_get(fx, "route") && json_obj_get(fx, "route")->type != JSON_NULL) ? "PRESENT" : NULL;
            const char *rsrc = (json_obj_get(fx, "route_source") && json_obj_get(fx, "route_source")->type == JSON_STRING ? json_obj_get(fx, "route_source")->str_val : NULL);
            if (!req_lock) {
                snprintf(pack, sizeof(pack), "none");
            } else if ((!model || !*model) && (!provider || !*provider)) {
                snprintf(pack, sizeof(pack), "require_model_lock was set but no model/provider was provided|400");
            } else if ((!route || !*route) || (rsrc && strcmp(rsrc, "global") == 0)) {
                snprintf(pack, sizeof(pack), "Requested Browser model lock cannot be routed; refusing silent global fallback|409");
            } else {
                snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_lock_error");
    }
    return 0;
}
