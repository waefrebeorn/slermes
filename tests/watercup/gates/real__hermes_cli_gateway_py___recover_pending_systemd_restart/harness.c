/* gate: _recover_pending_systemd_restart */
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
        WCUP_BEGIN("_recover_pending_systemd_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *props = json_obj_get(fx, "props");
            int nprops = (props && props->type == JSON_OBJECT) ? (int)props->c.count : 0;
            int result = 0;
            if (nprops == 0) result = 0;
            else if (!(json_obj_get(fx, "restart_requested") && json_obj_get(fx, "restart_requested")->type == JSON_BOOL && json_obj_get(fx, "restart_requested")->bool_val ? 1 : 0)) result = 0;
            else {
                const char *as = (props && json_obj_get(props, "ActiveState") && json_obj_get(props, "ActiveState")->type == JSON_STRING) ? json_obj_get(props, "ActiveState")->str_val : "";
                const char *ss = (props && json_obj_get(props, "SubState") && json_obj_get(props, "SubState")->type == JSON_STRING) ? json_obj_get(props, "SubState")->str_val : "";
                const char *ems = (props && json_obj_get(props, "ExecMainStatus") && json_obj_get(props, "ExecMainStatus")->type == JSON_STRING) ? json_obj_get(props, "ExecMainStatus")->str_val : "";
                const char *rs = (props && json_obj_get(props, "Result") && json_obj_get(props, "Result")->type == JSON_STRING) ? json_obj_get(props, "Result")->str_val : "";
                const char *gate_code = (json_obj_get(fx, "restart_exit_code") && json_obj_get(fx, "restart_exit_code")->type == JSON_STRING ? json_obj_get(fx, "restart_exit_code")->str_val : NULL);
                if (!strcmp(as, "activating") && !strcmp(ss, "auto-restart")) {
                    strncat(pack, "\xe2\x8f\xb3 Service restart already pending \xe2\x80\x94 waiting for systemd relaunch...|", sizeof(pack) - strlen(pack) - 1);
                    result = (json_obj_get(fx, "wait_result") && json_obj_get(fx, "wait_result")->type == JSON_BOOL && json_obj_get(fx, "wait_result")->bool_val ? 1 : 0);
                } else if (!strcmp(as, "failed") && ((gate_code && !strcmp(ems, gate_code)) || !strcmp(rs, "exit-code"))) {
                    strncat(pack, "\xe2\x86\xbb Clearing failed state for pending user service restart...|reset-failed,start|", sizeof(pack) - strlen(pack) - 1);
                    result = (json_obj_get(fx, "wait_result") && json_obj_get(fx, "wait_result")->type == JSON_BOOL && json_obj_get(fx, "wait_result")->bool_val ? 1 : 0);
                }
            }
            char tail[64];
            snprintf(tail, sizeof(tail), "%d", result);
            strncat(pack, tail, sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_recover_pending_systemd_restart");
    }
    return 0;
}
