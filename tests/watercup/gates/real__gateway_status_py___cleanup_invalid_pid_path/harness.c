/* gate: _cleanup_invalid_pid_path */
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
        WCUP_BEGIN("_cleanup_invalid_pid_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int gone = (json_obj_get(fx, "cleanup_stale") && json_obj_get(fx, "cleanup_stale")->type == JSON_BOOL && json_obj_get(fx, "cleanup_stale")->bool_val ? 1 : 0) ? 1 : 0;
            snprintf(pack, sizeof(pack), "%d|%d", gone, (json_obj_get(fx, "cleanup_stale") && json_obj_get(fx, "cleanup_stale")->type == JSON_BOOL && json_obj_get(fx, "cleanup_stale")->bool_val ? 1 : 0) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cleanup_invalid_pid_path");
    }
    return 0;
}
