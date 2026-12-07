/* gate: _draft_key */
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
        WCUP_BEGIN("_draft_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *chat = (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL);
            json_t *md = json_obj_get(fx, "metadata");
            const char *turn_id = NULL;
            const char *anchor = "";
            if (md && md->type == JSON_OBJECT) {
                json_t *a = json_obj_get(md, "message_id");
                json_t *b = json_obj_get(md, "reply_to_message_id");
                if (a && a->type == JSON_STRING && *a->str_val) turn_id = a->str_val;
                else if (b && b->type == JSON_STRING && *b->str_val) turn_id = b->str_val;
                json_t *t1 = json_obj_get(md, "thread_ts");
                json_t *t2 = json_obj_get(md, "thread_id");
                if (t1 && t1->type == JSON_STRING && *t1->str_val) anchor = t1->str_val;
                else if (t2 && t2->type == JSON_STRING && *t2->str_val) anchor = t2->str_val;
            }
            if (turn_id) snprintf(pack, sizeof(pack), "%s:turn:%s", chat ? chat : "", turn_id);
            else snprintf(pack, sizeof(pack), "%s:%s", chat ? chat : "", anchor);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_draft_key");
    }
    return 0;
}
