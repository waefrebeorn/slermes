/* gate: _resolve_continue_arg */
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
        WCUP_BEGIN("_resolve_continue_arg");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *cval = (json_obj_get(fx, "continue_val") && json_obj_get(fx, "continue_val")->type == JSON_STRING ? json_obj_get(fx, "continue_val")->str_val : NULL);
            const char *resolved = (json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL);
            if (!cval || !*cval) snprintf(pack, sizeof(pack), "none");
            else if (resolved && *resolved) snprintf(pack, sizeof(pack), "resume:%s", resolved);
            else snprintf(pack, sizeof(pack), "exit:1");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_continue_arg");
    }
    return 0;
}
