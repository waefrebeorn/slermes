/* gate: _wait_for_systemd_service_restart */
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
        WCUP_BEGIN("_wait_for_systemd_service_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *gs = (json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL);
            long long new_pid = (long long)(json_obj_get(fx, "new_pid") && json_obj_get(fx, "new_pid")->type == JSON_NUMBER ? json_obj_get(fx, "new_pid")->num_val : 0.0);
            if (gs && strcmp(gs, "running") == 0) {
                snprintf(pack, sizeof(pack), "\xe2\x9c\x93 User service restarted (PID %lld)|1", new_pid);
            } else if (gs && strcmp(gs, "degraded") == 0) {
                snprintf(pack, sizeof(pack), "\xe2\x9c\x93 User service restarted (PID %lld)|\xe2\x9a\xa0 User gateway is DEGRADED \xe2\x80\x94 see `slermes gateway status`|1", new_pid);
            } else {
                snprintf(pack, sizeof(pack), "none|0");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wait_for_systemd_service_restart");
    }
    return 0;
}
