/* gate: consume_takeover_marker_for_self */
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
        WCUP_BEGIN("consume_takeover_marker_for_self");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "consume_result") && json_obj_get(fx, "consume_result")->type == JSON_BOOL && json_obj_get(fx, "consume_result")->bool_val ? 1 : 0) ? "True" : "False", (json_obj_get(fx, "path_used") && json_obj_get(fx, "path_used")->type == JSON_STRING ? json_obj_get(fx, "path_used")->str_val : NULL) ? (json_obj_get(fx, "path_used") && json_obj_get(fx, "path_used")->type == JSON_STRING ? json_obj_get(fx, "path_used")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("consume_takeover_marker_for_self");
    }
    return 0;
}
