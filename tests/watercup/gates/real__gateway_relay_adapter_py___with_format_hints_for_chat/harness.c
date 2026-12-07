/* gate: _with_format_hints_for_chat */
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
        WCUP_BEGIN("_with_format_hints_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *md = json_obj_get(fx, "metadata");
            if (md && md->type == JSON_OBJECT && json_obj_get(md, "format_hints")) {
                snprintf(pack, sizeof(pack), "existing");
            } else if ((json_obj_get(fx, "has_hints") && json_obj_get(fx, "has_hints")->type == JSON_BOOL && json_obj_get(fx, "has_hints")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "stamped");
            } else {
                snprintf(pack, sizeof(pack), "plain");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_with_format_hints_for_chat");
    }
    return 0;
}
