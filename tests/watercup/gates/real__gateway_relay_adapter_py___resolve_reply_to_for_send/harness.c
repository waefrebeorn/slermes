/* gate: _resolve_reply_to_for_send */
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
        WCUP_BEGIN("_resolve_reply_to_for_send");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *reply_to = (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL);
            const char *out = NULL;
            if (reply_to && *reply_to) {
                json_t *md = json_obj_get(fx, "metadata");
                int has_thread = 0;
                if (md && md->type == JSON_OBJECT) {
                    json_t *a = json_obj_get(md, "thread_id");
                    json_t *b = json_obj_get(md, "thread_ts");
                    has_thread = (a && a->type == JSON_STRING && *a->str_val) || (b && b->type == JSON_STRING && *b->str_val);
                }
                int drop = (json_obj_get(fx, "is_slack_dm") && json_obj_get(fx, "is_slack_dm")->type == JSON_BOOL && json_obj_get(fx, "is_slack_dm")->bool_val ? 1 : 0) && !has_thread && !(json_obj_get(fx, "reply_in_thread") && json_obj_get(fx, "reply_in_thread")->type == JSON_BOOL && json_obj_get(fx, "reply_in_thread")->bool_val ? 1 : 0);
                out = drop ? NULL : reply_to;
            }
            snprintf(pack, sizeof(pack), "%s", out ? out : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_reply_to_for_send");
    }
    return 0;
}
