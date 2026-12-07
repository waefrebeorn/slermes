/* gate: _stamp_slack_session_thread */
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
        WCUP_BEGIN("_stamp_slack_session_thread");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *plat = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            const char *thr = (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL);
            const char *mid = (json_obj_get(fx, "message_id") && json_obj_get(fx, "message_id")->type == JSON_STRING ? json_obj_get(fx, "message_id")->str_val : NULL);
            const char *out = thr && *thr ? thr : NULL;
            if (!out && plat && strcmp(plat, "slack") == 0 && mid && *mid && (json_obj_get(fx, "reply_in_thread") && json_obj_get(fx, "reply_in_thread")->type == JSON_BOOL && json_obj_get(fx, "reply_in_thread")->bool_val ? 1 : 0) && (json_obj_get(fx, "dm_threads") && json_obj_get(fx, "dm_threads")->type == JSON_BOOL && json_obj_get(fx, "dm_threads")->bool_val ? 1 : 0)) out = mid;
            snprintf(pack, sizeof(pack), "%s", out ? out : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stamp_slack_session_thread");
    }
    return 0;
}
