/* gate: _guard_existing_gateway_process_conflict */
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
        WCUP_BEGIN("_guard_existing_gateway_process_conflict");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            if ((json_obj_get(fx, "replace") && json_obj_get(fx, "replace")->type == JSON_BOOL && json_obj_get(fx, "replace")->bool_val ? 1 : 0) || (json_obj_get(fx, "supervising") && json_obj_get(fx, "supervising")->type == JSON_BOOL && json_obj_get(fx, "supervising")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "ok");
            } else if (!((json_obj_get(fx, "has_pid") && json_obj_get(fx, "has_pid")->type == JSON_BOOL && json_obj_get(fx, "has_pid")->bool_val ? 1 : 0))) {
                snprintf(pack, sizeof(pack), "ok");
            } else {
                snprintf(pack, sizeof(pack), "exit:1|A gateway is already running (PID %lld), so your bots are most likely online already.", (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0));
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_guard_existing_gateway_process_conflict");
    }
    return 0;
}
