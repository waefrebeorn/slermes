/* gate: _scoped_lock_owner_state */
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
        WCUP_BEGIN("_scoped_lock_owner_state");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *out = "unknown";
            if (!(json_obj_get(fx, "pid_exists") && json_obj_get(fx, "pid_exists")->type == JSON_BOOL && json_obj_get(fx, "pid_exists")->bool_val ? 1 : 0)) out = "exited";
            else if ((json_obj_get(fx, "live_known") && json_obj_get(fx, "live_known")->type == JSON_BOOL && json_obj_get(fx, "live_known")->bool_val ? 1 : 0) && (json_obj_get(fx, "live_start") && json_obj_get(fx, "live_start")->type == JSON_NUMBER ? json_obj_get(fx, "live_start")->num_val : 0.0) == (json_obj_get(fx, "owner_start") && json_obj_get(fx, "owner_start")->type == JSON_NUMBER ? json_obj_get(fx, "owner_start")->num_val : 0.0)) out = "same";
            else if ((json_obj_get(fx, "live_known") && json_obj_get(fx, "live_known")->type == JSON_BOOL && json_obj_get(fx, "live_known")->bool_val ? 1 : 0)) out = "exited";
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_scoped_lock_owner_state");
    }
    return 0;
}
