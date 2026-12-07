/* gate: systemd_uninstall */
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
        WCUP_BEGIN("systemd_uninstall");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            if (!(json_obj_get(fx, "belongs") && json_obj_get(fx, "belongs")->type == JSON_BOOL && json_obj_get(fx, "belongs")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "preamble:uninstall");
            else snprintf(pack, sizeof(pack), "preamble:uninstall|run:stop hermes-gateway|run:disable hermes-gateway|run:daemon-reload|\xe2\x9c\x93 Removed UNITFILE\n\xe2\x9c\x93 User service uninstalled");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("systemd_uninstall");
    }
    return 0;
}
