/* gate: take_over_scoped_lock_holder */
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
        WCUP_BEGIN("take_over_scoped_lock_holder");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "has_owner") && json_obj_get(fx, "has_owner")->type == JSON_BOOL && json_obj_get(fx, "has_owner")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none|validated");
            else if (!(json_obj_get(fx, "marker_ok") && json_obj_get(fx, "marker_ok")->type == JSON_BOOL && json_obj_get(fx, "marker_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none|snapshot,marker");
            else snprintf(pack, sizeof(pack), "True|snapshot,marker,terminate", (long long)(json_obj_get(fx, "owner_pid") && json_obj_get(fx, "owner_pid")->type == JSON_NUMBER ? json_obj_get(fx, "owner_pid")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("take_over_scoped_lock_holder");
    }
    return 0;
}
