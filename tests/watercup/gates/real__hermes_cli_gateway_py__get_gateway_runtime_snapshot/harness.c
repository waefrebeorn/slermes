/* gate: get_gateway_runtime_snapshot */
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
        WCUP_BEGIN("get_gateway_runtime_snapshot");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            if ((json_obj_get(fx, "is_termux") && json_obj_get(fx, "is_termux")->type == JSON_BOOL && json_obj_get(fx, "is_termux")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "Termux / manual process|0|0|%lld", (long long)(json_obj_get(fx, "npids") && json_obj_get(fx, "npids")->type == JSON_NUMBER ? json_obj_get(fx, "npids")->num_val : 0.0));
            } else if ((json_obj_get(fx, "is_linux") && json_obj_get(fx, "is_linux")->type == JSON_BOOL && json_obj_get(fx, "is_linux")->bool_val ? 1 : 0) && (json_obj_get(fx, "is_container") && json_obj_get(fx, "is_container")->type == JSON_BOOL && json_obj_get(fx, "is_container")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "docker (foreground)|0|0|%lld", (long long)(json_obj_get(fx, "npids") && json_obj_get(fx, "npids")->type == JSON_NUMBER ? json_obj_get(fx, "npids")->num_val : 0.0));
            } else if ((json_obj_get(fx, "supports_systemd") && json_obj_get(fx, "supports_systemd")->type == JSON_BOOL && json_obj_get(fx, "supports_systemd")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "systemd (%s)|%d|%d|%lld", (json_obj_get(fx, "selected_system") && json_obj_get(fx, "selected_system")->type == JSON_BOOL && json_obj_get(fx, "selected_system")->bool_val ? 1 : 0) ? "system" : "user", (json_obj_get(fx, "installed") && json_obj_get(fx, "installed")->type == JSON_BOOL && json_obj_get(fx, "installed")->bool_val ? 1 : 0), (json_obj_get(fx, "running") && json_obj_get(fx, "running")->type == JSON_BOOL && json_obj_get(fx, "running")->bool_val ? 1 : 0), (long long)(json_obj_get(fx, "npids") && json_obj_get(fx, "npids")->type == JSON_NUMBER ? json_obj_get(fx, "npids")->num_val : 0.0));
            } else {
                snprintf(pack, sizeof(pack), "other|0|0|%lld", (long long)(json_obj_get(fx, "npids") && json_obj_get(fx, "npids")->type == JSON_NUMBER ? json_obj_get(fx, "npids")->num_val : 0.0));
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_gateway_runtime_snapshot");
    }
    return 0;
}
