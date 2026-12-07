/* gate: _apply_slack_thread_anchor */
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
        WCUP_BEGIN("_apply_slack_thread_anchor");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            const char *eff = (json_obj_get(fx, "effective") && json_obj_get(fx, "effective")->type == JSON_STRING ? json_obj_get(fx, "effective")->str_val : NULL);
            const char *reply_to = (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL);
            json_t *md = json_obj_get(fx, "metadata");
            const char *plat = NULL;
            {
                json_t *pbc = json_obj_get(fx, "platform_by_chat");
                const char *cid = (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL);
                json_t *pv = (pbc && pbc->type == JSON_OBJECT && cid) ? json_obj_get(pbc, cid) : NULL;
                if (pv && pv->type == JSON_STRING) plat = pv->str_val;
            }
            int has_thread = 0;
            if (md && md->type == JSON_OBJECT) {
                json_t *tv = json_obj_get(md, "thread_id");
                json_t *tsv = json_obj_get(md, "thread_ts");
                has_thread = (tv && tv->type == JSON_STRING && *tv->str_val) || (tsv && tsv->type == JSON_STRING && *tsv->str_val);
            }
            const char *mirror = NULL;
            if (md && md->type == JSON_OBJECT) {
                json_t *mv = json_obj_get(md, "reply_to_message_id");
                if (mv && mv->type == JSON_STRING) mirror = mv->str_val;
            }
            if (eff) {
                snprintf(pack, sizeof(pack), "%s|mirror:%s|thread:%s", eff, mirror ? mirror : "none", (plat && strcmp(plat, "slack") == 0 && !has_thread) ? eff : "none");
            } else {
                snprintf(pack, sizeof(pack), "none|mirror:%s|thread:%s", (reply_to && *reply_to) ? "none" : (mirror ? mirror : "none"), has_thread ? "pre" : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_slack_thread_anchor");
    }
    return 0;
}
