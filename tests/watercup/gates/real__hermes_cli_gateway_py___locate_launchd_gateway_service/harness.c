/* gate: _locate_launchd_gateway_service */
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
        WCUP_BEGIN("_locate_launchd_gateway_service");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            long long uid = (long long)(json_obj_get(fx, "uid") && json_obj_get(fx, "uid")->type == JSON_NUMBER ? json_obj_get(fx, "uid")->num_val : 0.0);
            int gui_loaded = (json_obj_get(fx, "gui_loaded") && json_obj_get(fx, "gui_loaded")->type == JSON_BOOL && json_obj_get(fx, "gui_loaded")->bool_val ? 1 : 0);
            int user_loaded = (json_obj_get(fx, "user_loaded") && json_obj_get(fx, "user_loaded")->type == JSON_BOOL && json_obj_get(fx, "user_loaded")->bool_val ? 1 : 0);
            if (gui_loaded) snprintf(pack, sizeof(pack), "gui/%lld|%lld", uid, (long long)(json_obj_get(fx, "gui_pid") && json_obj_get(fx, "gui_pid")->type == JSON_NUMBER ? json_obj_get(fx, "gui_pid")->num_val : 0.0));
            else if (user_loaded) snprintf(pack, sizeof(pack), "user/%lld|%lld", uid, (long long)(json_obj_get(fx, "user_pid") && json_obj_get(fx, "user_pid")->type == JSON_NUMBER ? json_obj_get(fx, "user_pid")->num_val : 0.0));
            else snprintf(pack, sizeof(pack), "none|none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_locate_launchd_gateway_service");
    }
    return 0;
}
