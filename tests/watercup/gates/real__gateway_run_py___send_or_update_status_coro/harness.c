/* gate: _send_or_update_status_coro decision */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_approval_outcome_core(int kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_send_or_update_status_coro");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int has = (json_obj_get(fx, "has_sender") && json_obj_get(fx, "has_sender")->type == JSON_BOOL && json_obj_get(fx, "has_sender")->bool_val) ? 1 : 0;
        const char *chat = json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : "";
        const char *key = json_obj_get(fx, "status_key") && json_obj_get(fx, "status_key")->type == JSON_STRING ? json_obj_get(fx, "status_key")->str_val : "";
        const char *content = json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : "";
        char pack[1024];
        if (has) {
            snprintf(pack, sizeof(pack), "sender:%s|%s|%s", chat, key, content);
        } else {
            snprintf(pack, sizeof(pack), "send:%s|%s", chat, content);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_send_or_update_status_coro");
    }
    return 0;
}
