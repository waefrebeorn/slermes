/* gate: _thread_metadata_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_thread_meta_core(const char *thread_id, const char *platform, const char *scope_id, const char *chat_type, const char *message_id, const char *reply_to_id, const char *profile, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_thread_metadata_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tm[4096];
        gw_thread_meta_core((json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL), (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "scope_id") && json_obj_get(fx, "scope_id")->type == JSON_STRING ? json_obj_get(fx, "scope_id")->str_val : NULL), (json_obj_get(fx, "chat_type") && json_obj_get(fx, "chat_type")->type == JSON_STRING ? json_obj_get(fx, "chat_type")->str_val : NULL), (json_obj_get(fx, "message_id") && json_obj_get(fx, "message_id")->type == JSON_STRING ? json_obj_get(fx, "message_id")->str_val : NULL), (json_obj_get(fx, "reply_to_id") && json_obj_get(fx, "reply_to_id")->type == JSON_STRING ? json_obj_get(fx, "reply_to_id")->str_val : NULL), (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL), tm, sizeof(tm));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", tm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_thread_metadata_for_source");
    }
    return 0;
}
