/* gate: _format_exec_approval */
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
        WCUP_BEGIN("_format_exec_approval");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s|%s|%d|%d|%s", (json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL) ? (json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL) : "", (json_obj_get(fx, "description") && json_obj_get(fx, "description")->type == JSON_STRING ? json_obj_get(fx, "description")->str_val : NULL) ? (json_obj_get(fx, "description") && json_obj_get(fx, "description")->type == JSON_STRING ? json_obj_get(fx, "description")->str_val : NULL) : "DEFAULT_REASON", (json_obj_get(fx, "smart_denied") && json_obj_get(fx, "smart_denied")->type == JSON_BOOL && json_obj_get(fx, "smart_denied")->bool_val ? 1 : 0), (json_obj_get(fx, "full_shown") && json_obj_get(fx, "full_shown")->type == JSON_BOOL && json_obj_get(fx, "full_shown")->bool_val ? 1 : 0), (json_obj_get(fx, "rendered") && json_obj_get(fx, "rendered")->type == JSON_STRING ? json_obj_get(fx, "rendered")->str_val : NULL) ? (json_obj_get(fx, "rendered") && json_obj_get(fx, "rendered")->type == JSON_STRING ? json_obj_get(fx, "rendered")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_exec_approval");
    }
    return 0;
}
