/* gate: systemd_stop */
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
        WCUP_BEGIN("systemd_stop");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "preamble:stop|refuse:stop:%s|sync:%s|mark|run:stop hermes-gateway|\xe2\x9c\x93 %s service stopped", (json_obj_get(fx, "preamble_system") && json_obj_get(fx, "preamble_system")->type == JSON_BOOL && json_obj_get(fx, "preamble_system")->bool_val ? 1 : 0) ? "1" : "0", (json_obj_get(fx, "preamble_system") && json_obj_get(fx, "preamble_system")->type == JSON_BOOL && json_obj_get(fx, "preamble_system")->bool_val ? 1 : 0) ? "1" : "0", (json_obj_get(fx, "preamble_system") && json_obj_get(fx, "preamble_system")->type == JSON_BOOL && json_obj_get(fx, "preamble_system")->bool_val ? 1 : 0) ? "System" : "User");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("systemd_stop");
    }
    return 0;
}
