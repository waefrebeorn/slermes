/* gate: get_pending_message */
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
        WCUP_BEGIN("get_pending_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "token") && json_obj_get(fx, "token")->type == JSON_STRING ? json_obj_get(fx, "token")->str_val : NULL) ? (json_obj_get(fx, "token") && json_obj_get(fx, "token")->type == JSON_STRING ? json_obj_get(fx, "token")->str_val : NULL) : "none", (json_obj_get(fx, "present") && json_obj_get(fx, "present")->type == JSON_BOOL && json_obj_get(fx, "present")->bool_val ? 1 : 0) ? "gone" : "absent");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_pending_message");
    }
    return 0;
}
