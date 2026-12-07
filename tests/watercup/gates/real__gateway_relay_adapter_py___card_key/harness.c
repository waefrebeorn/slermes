/* gate: _card_key */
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
        WCUP_BEGIN("_card_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *reply_to = (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL);
            json_t *md = json_obj_get(fx, "metadata");
            const char *anchor = NULL;
            if (reply_to && *reply_to) anchor = reply_to;
            else if (md && md->type == JSON_OBJECT) {
                static const char *kk[4] = {"message_id", "reply_to_message_id", "thread_ts", "thread_id"};
                for (int i = 0; i < 4 && !anchor; i++) {
                    json_t *v = json_obj_get(md, kk[i]);
                    if (v && v->type == JSON_STRING && *v->str_val) anchor = v->str_val;
                }
            }
            snprintf(pack, sizeof(pack), "turn:%s", anchor ? anchor : "root");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_card_key");
    }
    return 0;
}
