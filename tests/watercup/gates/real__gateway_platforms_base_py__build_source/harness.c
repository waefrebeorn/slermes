/* gate: build_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_build_source_core(const char *platform, const char *chat_id, const char *chat_type, const char *user_id, const char *thread_id, const char *chat_topic, const char *scope_id, const char *guild_id, const char *parent_chat_id, const char *message_id, int is_bot, int configured_bot, const char *profile, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char bs[2048];
        gw_build_source_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL), (json_obj_get(fx, "chat_type") && json_obj_get(fx, "chat_type")->type == JSON_STRING ? json_obj_get(fx, "chat_type")->str_val : NULL), (json_obj_get(fx, "user_id") && json_obj_get(fx, "user_id")->type == JSON_STRING ? json_obj_get(fx, "user_id")->str_val : NULL), (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL), (json_obj_get(fx, "chat_topic") && json_obj_get(fx, "chat_topic")->type == JSON_STRING ? json_obj_get(fx, "chat_topic")->str_val : NULL), (json_obj_get(fx, "scope_id") && json_obj_get(fx, "scope_id")->type == JSON_STRING ? json_obj_get(fx, "scope_id")->str_val : NULL), (json_obj_get(fx, "guild_id") && json_obj_get(fx, "guild_id")->type == JSON_STRING ? json_obj_get(fx, "guild_id")->str_val : NULL), (json_obj_get(fx, "parent_chat_id") && json_obj_get(fx, "parent_chat_id")->type == JSON_STRING ? json_obj_get(fx, "parent_chat_id")->str_val : NULL), (json_obj_get(fx, "message_id") && json_obj_get(fx, "message_id")->type == JSON_STRING ? json_obj_get(fx, "message_id")->str_val : NULL), (json_obj_get(fx, "is_bot") && json_obj_get(fx, "is_bot")->type == JSON_BOOL && json_obj_get(fx, "is_bot")->bool_val ? 1 : 0), (json_obj_get(fx, "configured_bot") && json_obj_get(fx, "configured_bot")->type == JSON_BOOL && json_obj_get(fx, "configured_bot")->bool_val ? 1 : 0), (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL), bs, sizeof(bs));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", bs);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_source");
    }
    return 0;
}
