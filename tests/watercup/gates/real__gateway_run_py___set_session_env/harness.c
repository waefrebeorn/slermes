/* gate: _set_session_env */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_set_session_env_core(const char *platform, const char *chat_id, const char *chat_type, const char *thread_id, const char *user_id, const char *session_key, const char *session_id, int async_delivery, const char *history_delivery, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_set_session_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char se[2048];
        gw_set_session_env_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL), (json_obj_get(fx, "chat_type") && json_obj_get(fx, "chat_type")->type == JSON_STRING ? json_obj_get(fx, "chat_type")->str_val : NULL), (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL), (json_obj_get(fx, "user_id") && json_obj_get(fx, "user_id")->type == JSON_STRING ? json_obj_get(fx, "user_id")->str_val : NULL), (json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL), (json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL), (json_obj_get(fx, "async_delivery") && json_obj_get(fx, "async_delivery")->type == JSON_BOOL && json_obj_get(fx, "async_delivery")->bool_val ? 1 : 0), (json_obj_get(fx, "history_delivery") && json_obj_get(fx, "history_delivery")->type == JSON_STRING ? json_obj_get(fx, "history_delivery")->str_val : NULL), se, sizeof(se));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", se);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_set_session_env");
    }
    return 0;
}
