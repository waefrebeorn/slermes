/* gate: _get_gateway_lock_path */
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
        WCUP_BEGIN("_get_gateway_lock_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *pidpath = (json_obj_get(fx, "pid_path") && json_obj_get(fx, "pid_path")->type == JSON_STRING ? json_obj_get(fx, "pid_path")->str_val : NULL);
            const char *home = (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL);
            if (pidpath && *pidpath) {
                char buf[512];
                snprintf(buf, sizeof(buf), "%s", pidpath);
                char *slash = strrchr(buf, '/');
                if (slash) slash[1] = '\0';
                strncat(buf, "gateway.lock", sizeof(buf) - strlen(buf) - 1);
                snprintf(pack, sizeof(pack), "%s", buf);
            } else {
                snprintf(pack, sizeof(pack), "%s/gateway.lock", home ? home : "");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_gateway_lock_path");
    }
    return 0;
}
