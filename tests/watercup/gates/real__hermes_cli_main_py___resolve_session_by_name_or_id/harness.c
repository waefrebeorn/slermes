/* gate: _resolve_session_by_name_or_id */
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
        WCUP_BEGIN("_resolve_session_by_name_or_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *direct = (json_obj_get(fx, "direct_id") && json_obj_get(fx, "direct_id")->type == JSON_STRING ? json_obj_get(fx, "direct_id")->str_val : NULL);
            const char *by_title = (json_obj_get(fx, "title_id") && json_obj_get(fx, "title_id")->type == JSON_STRING ? json_obj_get(fx, "title_id")->str_val : NULL);
            if (direct && *direct) snprintf(pack, sizeof(pack), "%s", direct);
            else snprintf(pack, sizeof(pack), "%s", (by_title && *by_title) ? by_title : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_session_by_name_or_id");
    }
    return 0;
}
