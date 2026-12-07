/* gate: _guard_supervised_gateway_conflict */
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
        WCUP_BEGIN("_guard_supervised_gateway_conflict");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int conflict = !(json_obj_get(fx, "force") && json_obj_get(fx, "force")->type == JSON_BOOL && json_obj_get(fx, "force")->bool_val ? 1 : 0) && !(json_obj_get(fx, "supervising") && json_obj_get(fx, "supervising")->type == JSON_BOOL && json_obj_get(fx, "supervising")->bool_val ? 1 : 0) && (json_obj_get(fx, "installed_probe") && json_obj_get(fx, "installed_probe")->type == JSON_BOOL && json_obj_get(fx, "installed_probe")->bool_val ? 1 : 0) && (json_obj_get(fx, "snap_installed") && json_obj_get(fx, "snap_installed")->type == JSON_BOOL && json_obj_get(fx, "snap_installed")->bool_val ? 1 : 0) && (json_obj_get(fx, "snap_running") && json_obj_get(fx, "snap_running")->type == JSON_BOOL && json_obj_get(fx, "snap_running")->bool_val ? 1 : 0);
            if (conflict) snprintf(pack, sizeof(pack), "exit:1|A gateway is already running under %s for this profile.", (json_obj_get(fx, "manager") && json_obj_get(fx, "manager")->type == JSON_STRING ? json_obj_get(fx, "manager")->str_val : NULL) ? (json_obj_get(fx, "manager") && json_obj_get(fx, "manager")->type == JSON_STRING ? json_obj_get(fx, "manager")->str_val : NULL) : "");
            else snprintf(pack, sizeof(pack), "ok");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_guard_supervised_gateway_conflict");
    }
    return 0;
}
