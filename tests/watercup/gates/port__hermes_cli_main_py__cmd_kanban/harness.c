/* gate: cmd_kanban */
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
        WCUP_BEGIN("cmd_kanban");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "called:%s|%s", (json_obj_get(fx, "tag") && json_obj_get(fx, "tag")->type == JSON_STRING ? json_obj_get(fx, "tag")->str_val : NULL) ? (json_obj_get(fx, "tag") && json_obj_get(fx, "tag")->type == JSON_STRING ? json_obj_get(fx, "tag")->str_val : NULL) : "", (json_obj_get(fx, "rc_str") && json_obj_get(fx, "rc_str")->type == JSON_STRING ? json_obj_get(fx, "rc_str")->str_val : NULL) ? (json_obj_get(fx, "rc_str") && json_obj_get(fx, "rc_str")->type == JSON_STRING ? json_obj_get(fx, "rc_str")->str_val : NULL) : "None");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_kanban");
    }
    return 0;
}
