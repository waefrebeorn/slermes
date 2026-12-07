/* gate: _user_systemd_private_socket_path */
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
        WCUP_BEGIN("_user_systemd_private_socket_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *rt = (json_obj_get(fx, "runtime_dir") && json_obj_get(fx, "runtime_dir")->type == JSON_STRING ? json_obj_get(fx, "runtime_dir")->str_val : NULL);
            snprintf(pack, sizeof(pack), "%s/systemd/private", rt ? rt : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_user_systemd_private_socket_path");
    }
    return 0;
}
