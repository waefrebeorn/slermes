/* gate: _user_systemd_socket_ready */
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
        WCUP_BEGIN("_user_systemd_socket_ready");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int dbus = (json_obj_get(fx, "dbus_exists") && json_obj_get(fx, "dbus_exists")->type == JSON_BOOL && json_obj_get(fx, "dbus_exists")->bool_val ? 1 : 0);
            int priv = (json_obj_get(fx, "private_exists") && json_obj_get(fx, "private_exists")->type == JSON_BOOL && json_obj_get(fx, "private_exists")->bool_val ? 1 : 0);
            int calls = dbus ? 1 : 2;
            snprintf(pack, sizeof(pack), "%d|%d", (dbus || priv) ? 1 : 0, calls);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_user_systemd_socket_ready");
    }
    return 0;
}
