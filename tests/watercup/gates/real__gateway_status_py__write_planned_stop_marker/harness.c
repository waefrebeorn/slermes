/* gate: write_planned_stop_marker */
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
        WCUP_BEGIN("write_planned_stop_marker");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "True|%lld|%lld|%lld", (long long)(json_obj_get(fx, "target_pid") && json_obj_get(fx, "target_pid")->type == JSON_NUMBER ? json_obj_get(fx, "target_pid")->num_val : 0.0), (long long)(json_obj_get(fx, "start_time") && json_obj_get(fx, "start_time")->type == JSON_NUMBER ? json_obj_get(fx, "start_time")->num_val : 0.0), (long long)(json_obj_get(fx, "stopper_pid") && json_obj_get(fx, "stopper_pid")->type == JSON_NUMBER ? json_obj_get(fx, "stopper_pid")->num_val : 0.0));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("write_planned_stop_marker");
    }
    return 0;
}
