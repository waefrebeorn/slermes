/* gate: get_systemd_linger_status */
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
        WCUP_BEGIN("get_systemd_linger_status");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *res;
            if ((json_obj_get(fx, "is_termux") && json_obj_get(fx, "is_termux")->type == JSON_BOOL && json_obj_get(fx, "is_termux")->bool_val ? 1 : 0)) res = "none|not supported in Termux";
            else if (!(json_obj_get(fx, "is_linux") && json_obj_get(fx, "is_linux")->type == JSON_BOOL && json_obj_get(fx, "is_linux")->bool_val ? 1 : 0)) res = "none|not supported on this platform";
            else if (!(json_obj_get(fx, "has_loginctl") && json_obj_get(fx, "has_loginctl")->type == JSON_BOOL && json_obj_get(fx, "has_loginctl")->bool_val ? 1 : 0)) res = "none|loginctl not found";
            else res = "other";
            snprintf(pack, sizeof(pack), "%s", res);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_systemd_linger_status");
    }
    return 0;
}
