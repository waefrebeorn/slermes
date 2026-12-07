/* gate: _dispatch_via_service_manager_if_s6 */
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
        WCUP_BEGIN("_dispatch_via_service_manager_if_s6");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *mgr = (json_obj_get(fx, "manager") && json_obj_get(fx, "manager")->type == JSON_STRING ? json_obj_get(fx, "manager")->str_val : NULL);
            const char *action = (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL);
            const char *profile = (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL);
            if (!mgr || strcmp(mgr, "s6") != 0) snprintf(pack, sizeof(pack), "False");
            else snprintf(pack, sizeof(pack), "True|%s:gateway-%s", action ? action : "", profile && *profile ? profile : "default");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_dispatch_via_service_manager_if_s6");
    }
    return 0;
}
