/* gate: systemd_restart */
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
        WCUP_BEGIN("systemd_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "preamble:restart|refuse:restart:%s|refresh:%s|run:show hermes-gateway --no-pager --property ActiveState,SubState,Result,ExecMainStatus,MainPID|run:reset-failed hermes-gateway|run:restart hermes-gateway|wait", json_obj_get(fx, "preamble_system") && json_obj_get(fx, "preamble_system")->type == JSON_BOOL && json_obj_get(fx, "preamble_system")->bool_val ? "1" : "0", json_obj_get(fx, "preamble_system") && json_obj_get(fx, "preamble_system")->type == JSON_BOOL && json_obj_get(fx, "preamble_system")->bool_val ? "1" : "0");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("systemd_restart");
    }
    return 0;
}
