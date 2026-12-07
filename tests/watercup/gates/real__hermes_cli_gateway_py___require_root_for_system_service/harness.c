/* gate: _require_root_for_system_service */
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
        WCUP_BEGIN("_require_root_for_system_service");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if ((json_obj_get(fx, "is_root") && json_obj_get(fx, "is_root")->type == JSON_BOOL && json_obj_get(fx, "is_root")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "ok");
            else {
                char buf[512];
                snprintf(buf, sizeof(buf), "SystemScopeRequiresRootError|System gateway %s requires root. Re-run with sudo.|%s", (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL) ? (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL) : "", (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL) ? (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL) : "");
                snprintf(pack, sizeof(pack), "%s", buf);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_require_root_for_system_service");
    }
    return 0;
}
