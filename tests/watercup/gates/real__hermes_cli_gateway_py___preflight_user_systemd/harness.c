/* gate: _preflight_user_systemd */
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
        WCUP_BEGIN("_preflight_user_systemd");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int ready = (json_obj_get(fx, "socket_ready") && json_obj_get(fx, "socket_ready")->type == JSON_BOOL && json_obj_get(fx, "socket_ready")->bool_val ? 1 : 0);
            int linger = (json_obj_get(fx, "linger_enabled") && json_obj_get(fx, "linger_enabled")->type == JSON_BOOL && json_obj_get(fx, "linger_enabled")->bool_val ? 1 : 0);
            int waited = (json_obj_get(fx, "wait_ok") && json_obj_get(fx, "wait_ok")->type == JSON_BOOL && json_obj_get(fx, "wait_ok")->bool_val ? 1 : 0);
            if (ready) snprintf(pack, sizeof(pack), "ok|ready");
            else if (linger && waited) snprintf(pack, sizeof(pack), "ok|waited");
            else snprintf(pack, sizeof(pack), "raise");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_preflight_user_systemd");
    }
    return 0;
}
