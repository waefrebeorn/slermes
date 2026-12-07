/* gate: _is_telegram_dm_topic_target */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_dm_topic_core(int platform_telegram, int thread_none, int chat_type_dm, int adapter_info_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_telegram_dm_topic_target");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_dm_topic_core((json_obj_get(fx, "is_telegram") && json_obj_get(fx, "is_telegram")->type == JSON_BOOL && json_obj_get(fx, "is_telegram")->bool_val ? 1 : 0), (json_obj_get(fx, "thread_none") && json_obj_get(fx, "thread_none")->type == JSON_BOOL && json_obj_get(fx, "thread_none")->bool_val ? 1 : 0), (json_obj_get(fx, "chat_dm") && json_obj_get(fx, "chat_dm")->type == JSON_BOOL && json_obj_get(fx, "chat_dm")->bool_val ? 1 : 0),
            json_obj_get(fx, "adapter_kind") && json_obj_get(fx, "adapter_kind")->type == JSON_NUMBER ? (int)json_obj_get(fx, "adapter_kind")->num_val : 0);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_telegram_dm_topic_target");
    }
    return 0;
}
