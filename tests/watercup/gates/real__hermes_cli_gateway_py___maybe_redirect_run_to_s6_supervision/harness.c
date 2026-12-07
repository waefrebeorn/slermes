/* gate: _maybe_redirect_run_to_s6_supervision */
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
        WCUP_BEGIN("_maybe_redirect_run_to_s6_supervision");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int no_sup = (json_obj_get(fx, "no_supervise") && json_obj_get(fx, "no_supervise")->type == JSON_BOOL && json_obj_get(fx, "no_supervise")->bool_val ? 1 : 0);
            int child = (json_obj_get(fx, "supervised_child") && json_obj_get(fx, "supervised_child")->type == JSON_BOOL && json_obj_get(fx, "supervised_child")->bool_val ? 1 : 0);
            int dispatched = (json_obj_get(fx, "dispatch_ok") && json_obj_get(fx, "dispatch_ok")->type == JSON_BOOL && json_obj_get(fx, "dispatch_ok")->bool_val ? 1 : 0);
            int r = (!no_sup && !child && dispatched) ? 1 : 0;
            snprintf(pack, sizeof(pack), "%d", r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_maybe_redirect_run_to_s6_supervision");
    }
    return 0;
}
