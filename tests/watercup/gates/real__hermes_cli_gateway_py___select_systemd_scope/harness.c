/* gate: _select_systemd_scope */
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
        WCUP_BEGIN("_select_systemd_scope");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int system = (json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? 1 : 0);
            int sys_exists = (json_obj_get(fx, "system_exists") && json_obj_get(fx, "system_exists")->type == JSON_BOOL && json_obj_get(fx, "system_exists")->bool_val ? 1 : 0);
            int user_exists = (json_obj_get(fx, "user_exists") && json_obj_get(fx, "user_exists")->type == JSON_BOOL && json_obj_get(fx, "user_exists")->bool_val ? 1 : 0);
            int calls = 0;
            int r;
            if (system) { r = 1; }
            else { calls = 2; r = sys_exists && !user_exists; }
            snprintf(pack, sizeof(pack), "%d|%d", r, calls);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_select_systemd_scope");
    }
    return 0;
}
