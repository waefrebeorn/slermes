/* gate: _is_service_running */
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
        WCUP_BEGIN("_is_service_running");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "supports_systemd") && json_obj_get(fx, "supports_systemd")->type == JSON_BOOL && json_obj_get(fx, "supports_systemd")->bool_val ? 1 : 0)) {
                int r = (json_obj_get(fx, "active_user") && json_obj_get(fx, "active_user")->type == JSON_BOOL && json_obj_get(fx, "active_user")->bool_val ? 1 : 0) || (json_obj_get(fx, "active_system") && json_obj_get(fx, "active_system")->type == JSON_BOOL && json_obj_get(fx, "active_system")->bool_val ? 1 : 0);
                snprintf(pack, sizeof(pack), "%d", r);
            } else if ((json_obj_get(fx, "is_macos") && json_obj_get(fx, "is_macos")->type == JSON_BOOL && json_obj_get(fx, "is_macos")->bool_val ? 1 : 0) && (json_obj_get(fx, "plist_exists") && json_obj_get(fx, "plist_exists")->type == JSON_BOOL && json_obj_get(fx, "plist_exists")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "%d", (json_obj_get(fx, "launchd_registered") && json_obj_get(fx, "launchd_registered")->type == JSON_BOOL && json_obj_get(fx, "launchd_registered")->bool_val ? 1 : 0));
            } else {
                snprintf(pack, sizeof(pack), "%d", (json_obj_get(fx, "pids_count") && json_obj_get(fx, "pids_count")->type == JSON_NUMBER ? json_obj_get(fx, "pids_count")->num_val : 0.0) > 0 ? 1 : 0);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_service_running");
    }
    return 0;
}
