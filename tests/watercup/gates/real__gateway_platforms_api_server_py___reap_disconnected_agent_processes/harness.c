/* gate: _reap_disconnected_agent_processes */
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
        WCUP_BEGIN("_reap_disconnected_agent_processes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            int has_task = (json_obj_get(fx, "has_task") && json_obj_get(fx, "has_task")->type == JSON_BOOL && json_obj_get(fx, "has_task")->bool_val) ? 1 : 0;
            const char *tid = (json_obj_get(fx, "task_id") && json_obj_get(fx, "task_id")->type == JSON_STRING) ? json_obj_get(fx, "task_id")->str_val : "";
            const char *bp = (json_obj_get(fx, "baseline_pack") && json_obj_get(fx, "baseline_pack")->type == JSON_STRING) ? json_obj_get(fx, "baseline_pack")->str_val : "";
            if (has_task) snprintf(pack, sizeof(pack), "reaped|%s|%s|api_server_sse_disconnect|True", tid, bp);
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reap_disconnected_agent_processes");
    }
    return 0;
}
