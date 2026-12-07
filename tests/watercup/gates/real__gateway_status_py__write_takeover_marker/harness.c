/* gate: write_takeover_marker */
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
        WCUP_BEGIN("write_takeover_marker");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *th = (json_obj_get(fx, "target_home") && json_obj_get(fx, "target_home")->type == JSON_STRING ? json_obj_get(fx, "target_home")->str_val : NULL);
            const char *use = (th && *th) ? th : (json_obj_get(fx, "process_home") && json_obj_get(fx, "process_home")->type == JSON_STRING ? json_obj_get(fx, "process_home")->str_val : NULL);
            snprintf(pack, sizeof(pack), "True|%lld|%lld|%s|%lld|%s", (long long)(json_obj_get(fx, "target_pid") && json_obj_get(fx, "target_pid")->type == JSON_NUMBER ? json_obj_get(fx, "target_pid")->num_val : 0.0), (long long)(json_obj_get(fx, "target_start") && json_obj_get(fx, "target_start")->type == JSON_NUMBER ? json_obj_get(fx, "target_start")->num_val : 0.0), use ? use : "", (long long)(json_obj_get(fx, "stopper_pid") && json_obj_get(fx, "stopper_pid")->type == JSON_NUMBER ? json_obj_get(fx, "stopper_pid")->num_val : 0.0), (json_obj_get(fx, "process_home") && json_obj_get(fx, "process_home")->type == JSON_STRING ? json_obj_get(fx, "process_home")->str_val : NULL) ? (json_obj_get(fx, "process_home") && json_obj_get(fx, "process_home")->type == JSON_STRING ? json_obj_get(fx, "process_home")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("write_takeover_marker");
    }
    return 0;
}
