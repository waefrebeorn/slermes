/* gate: _thread_metadata_for_target */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_thread_metadata_core(int is_telegram_dm_topic, const char *thread_id, const char *reply_to, int is_slack);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_thread_metadata_for_target");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_thread_metadata_core((json_obj_get(fx, "dm_topic") && json_obj_get(fx, "dm_topic")->type == JSON_BOOL && json_obj_get(fx, "dm_topic")->bool_val ? 1 : 0), (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL),
            json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL,
            json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING && strcmp(json_obj_get(fx, "platform")->str_val, "slack") == 0 ? 1 : 0);
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_thread_metadata_for_target");
    }
    return 0;
}
