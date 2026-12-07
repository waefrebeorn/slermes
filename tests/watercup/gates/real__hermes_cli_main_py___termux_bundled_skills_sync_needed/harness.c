/* gate: _termux_bundled_skills_sync_needed */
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
        WCUP_BEGIN("_termux_bundled_skills_sync_needed");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int out = !(json_obj_get(fx, "is_termux") && json_obj_get(fx, "is_termux")->type == JSON_BOOL && json_obj_get(fx, "is_termux")->bool_val ? 1 : 0) || (json_obj_get(fx, "force_env") && json_obj_get(fx, "force_env")->type == JSON_BOOL && json_obj_get(fx, "force_env")->bool_val ? 1 : 0) || (json_obj_get(fx, "stamp_differs") && json_obj_get(fx, "stamp_differs")->type == JSON_BOOL && json_obj_get(fx, "stamp_differs")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_termux_bundled_skills_sync_needed");
    }
    return 0;
}
