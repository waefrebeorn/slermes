/* gate: _drain_session_stream_task_on_disconnect */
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
        WCUP_BEGIN("_drain_session_stream_task_on_disconnect");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "agent_present") && json_obj_get(fx, "agent_present")->type == JSON_BOOL && json_obj_get(fx, "agent_present")->bool_val ? 1 : 0) ? ((json_obj_get(fx, "task_done") && json_obj_get(fx, "task_done")->type == JSON_BOOL && json_obj_get(fx, "task_done")->bool_val ? 1 : 0) ? "interrupted" : "interrupted|awaited") : ((json_obj_get(fx, "task_done") && json_obj_get(fx, "task_done")->type == JSON_BOOL && json_obj_get(fx, "task_done")->bool_val ? 1 : 0) ? "noop" : "cancelled"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_drain_session_stream_task_on_disconnect");
    }
    return 0;
}
