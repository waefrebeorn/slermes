/* gate: get_installed_systemd_scopes */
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
        WCUP_BEGIN("get_installed_systemd_scopes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            int user_ex = (json_obj_get(fx, "user_exists") && json_obj_get(fx, "user_exists")->type == JSON_BOOL && json_obj_get(fx, "user_exists")->bool_val ? 1 : 0);
            int sys_ex = (json_obj_get(fx, "system_exists") && json_obj_get(fx, "system_exists")->type == JSON_BOOL && json_obj_get(fx, "system_exists")->bool_val ? 1 : 0);
            int same = (json_obj_get(fx, "same_path") && json_obj_get(fx, "same_path")->type == JSON_BOOL && json_obj_get(fx, "same_path")->bool_val ? 1 : 0);
            if (user_ex) strncat(pack, "user", sizeof(pack) - strlen(pack) - 1);
            if (sys_ex && !(same && user_ex)) {
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "system", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_installed_systemd_scopes");
    }
    return 0;
}
