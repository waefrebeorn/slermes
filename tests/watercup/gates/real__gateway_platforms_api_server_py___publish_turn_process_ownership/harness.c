/* gate: _publish_turn_process_ownership */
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
        WCUP_BEGIN("_publish_turn_process_ownership");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%%lld|%s|BASE", (long long)(json_obj_get(fx, "epoch") && json_obj_get(fx, "epoch")->type == JSON_NUMBER ? json_obj_get(fx, "epoch")->num_val : 0.0), (json_obj_get(fx, "task_id") && json_obj_get(fx, "task_id")->type == JSON_STRING ? json_obj_get(fx, "task_id")->str_val : NULL) ? (json_obj_get(fx, "task_id") && json_obj_get(fx, "task_id")->type == JSON_STRING ? json_obj_get(fx, "task_id")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_publish_turn_process_ownership");
    }
    return 0;
}
