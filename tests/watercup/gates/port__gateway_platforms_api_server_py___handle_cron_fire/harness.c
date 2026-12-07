/* gate: _handle_cron_fire */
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
        WCUP_BEGIN("_handle_cron_fire");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "claims_none") && json_obj_get(fx, "claims_none")->type == JSON_BOOL && json_obj_get(fx, "claims_none")->bool_val ? 1 : 0) ? "401" : ((json_obj_get(fx, "draining") && json_obj_get(fx, "draining")->type == JSON_BOOL && json_obj_get(fx, "draining")->bool_val ? 1 : 0) ? "DRAIN" : ((json_obj_get(fx, "missing_job") && json_obj_get(fx, "missing_job")->type == JSON_BOOL && json_obj_get(fx, "missing_job")->bool_val ? 1 : 0) ? "400" : "PROCEED")));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_cron_fire");
    }
    return 0;
}
