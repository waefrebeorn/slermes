/* gate: _warn_reclamation_no_op */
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
        WCUP_BEGIN("_warn_reclamation_no_op");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int over = (json_obj_get(fx, "over_threshold") && json_obj_get(fx, "over_threshold")->type == JSON_BOOL && json_obj_get(fx, "over_threshold")->bool_val ? 1 : 0);
            int dup = (json_obj_get(fx, "is_dup") && json_obj_get(fx, "is_dup")->type == JSON_BOOL && json_obj_get(fx, "is_dup")->bool_val ? 1 : 0);
            const char *reason = (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL);
            long long rearm = (long long)(json_obj_get(fx, "rearm") && json_obj_get(fx, "rearm")->type == JSON_NUMBER ? json_obj_get(fx, "rearm")->num_val : 0.0);
            if (!over) snprintf(pack, sizeof(pack), "none");
            else if (dup) snprintf(pack, sizeof(pack), "dup");
            else snprintf(pack, sizeof(pack), "%s|%lld", reason ? reason : "", rearm);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_warn_reclamation_no_op");
    }
    return 0;
}
