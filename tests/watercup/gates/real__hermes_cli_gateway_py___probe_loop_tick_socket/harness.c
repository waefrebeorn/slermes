/* gate: _probe_loop_tick_socket */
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
        WCUP_BEGIN("_probe_loop_tick_socket");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int is_sock = (json_obj_get(fx, "is_socket") && json_obj_get(fx, "is_socket")->type == JSON_BOOL && json_obj_get(fx, "is_socket")->bool_val ? 1 : 0);
            if (!is_sock) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                snprintf(pack, sizeof(pack), "%s|AF_UNIX|%s", (json_obj_get(fx, "result") && json_obj_get(fx, "result")->type == JSON_STRING ? json_obj_get(fx, "result")->str_val : NULL) ? (json_obj_get(fx, "result") && json_obj_get(fx, "result")->type == JSON_STRING ? json_obj_get(fx, "result")->str_val : NULL) : "none", (json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL) ? (json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL) : "");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_probe_loop_tick_socket");
    }
    return 0;
}
