/* gate: _with_status_thread_anchor */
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
        WCUP_BEGIN("_with_status_thread_anchor");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *md = json_obj_get(fx, "metadata");
            const char *thr = NULL;
            if (md && md->type == JSON_OBJECT) {
                json_t *a = json_obj_get(md, "thread_id");
                json_t *b = json_obj_get(md, "thread_ts");
                if (a && a->type == JSON_STRING && *a->str_val) thr = a->str_val;
                else if (b && b->type == JSON_STRING && *b->str_val) thr = b->str_val;
            }
            if (!thr && (json_obj_get(fx, "is_slack_dm") && json_obj_get(fx, "is_slack_dm")->type == JSON_BOOL && json_obj_get(fx, "is_slack_dm")->bool_val ? 1 : 0)) {
                const char *anchor = (json_obj_get(fx, "anchor") && json_obj_get(fx, "anchor")->type == JSON_STRING ? json_obj_get(fx, "anchor")->str_val : NULL);
                thr = (anchor && *anchor) ? anchor : (json_obj_get(fx, "last_ts") && json_obj_get(fx, "last_ts")->type == JSON_STRING ? json_obj_get(fx, "last_ts")->str_val : NULL);
            }
            snprintf(pack, sizeof(pack), "%s", thr ? thr : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_with_status_thread_anchor");
    }
    return 0;
}
