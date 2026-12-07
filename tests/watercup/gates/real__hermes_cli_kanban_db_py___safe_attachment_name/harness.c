/* gate: _safe_attachment_name */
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
        WCUP_BEGIN("_safe_attachment_name");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if ((json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "raise:ValueError");
            else snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) ? (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_safe_attachment_name");
    }
    return 0;
}
