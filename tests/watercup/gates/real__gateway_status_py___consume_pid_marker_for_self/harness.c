/* gate: _consume_pid_marker_for_self */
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
        WCUP_BEGIN("_consume_pid_marker_for_self");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "parsed") && json_obj_get(fx, "parsed")->type == JSON_BOOL && json_obj_get(fx, "parsed")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False");
            else if ((json_obj_get(fx, "home_ok") && json_obj_get(fx, "home_ok")->type == JSON_BOOL && json_obj_get(fx, "home_ok")->bool_val ? 1 : 0) && (json_obj_get(fx, "matches") && json_obj_get(fx, "matches")->type == JSON_BOOL && json_obj_get(fx, "matches")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "True|consumed");
            else snprintf(pack, sizeof(pack), "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_consume_pid_marker_for_self");
    }
    return 0;
}
