/* gate: _reply_anchor_for_event */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_reply_anchor_core(int has_override, const char *override_v, int is_slack_no_thread, int is_telegram, int thread_present, const char *chat_type, const char *message_id, const char *reply_to, int registered_trait, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reply_anchor_for_event");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ra[512];
        if ((json_obj_get(fx, "internal") && json_obj_get(fx, "internal")->type == JSON_BOOL && json_obj_get(fx, "internal")->bool_val ? 1 : 0)) snprintf(ra, sizeof(ra), "none");
        else gw_reply_anchor_core((json_obj_get(fx, "override") && json_obj_get(fx, "override")->type == JSON_STRING ? json_obj_get(fx, "override")->str_val : NULL) ? 1 : 0, (json_obj_get(fx, "override") && json_obj_get(fx, "override")->type == JSON_STRING ? json_obj_get(fx, "override")->str_val : NULL), (json_obj_get(fx, "slack_no_thread") && json_obj_get(fx, "slack_no_thread")->type == JSON_BOOL && json_obj_get(fx, "slack_no_thread")->bool_val ? 1 : 0) && (json_obj_get(fx, "platform_is_slack") && json_obj_get(fx, "platform_is_slack")->type == JSON_BOOL && json_obj_get(fx, "platform_is_slack")->bool_val ? 1 : 0), (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING && strcmp(json_obj_get(fx, "platform")->str_val, "telegram") == 0), (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL) ? 1 : 0, (json_obj_get(fx, "chat_type") && json_obj_get(fx, "chat_type")->type == JSON_STRING ? json_obj_get(fx, "chat_type")->str_val : NULL), (json_obj_get(fx, "message_id") && json_obj_get(fx, "message_id")->type == JSON_STRING ? json_obj_get(fx, "message_id")->str_val : NULL), (json_obj_get(fx, "reply_to_id") && json_obj_get(fx, "reply_to_id")->type == JSON_STRING ? json_obj_get(fx, "reply_to_id")->str_val : NULL), (json_obj_get(fx, "trait") && json_obj_get(fx, "trait")->type == JSON_BOOL && json_obj_get(fx, "trait")->bool_val ? 1 : 0), ra, sizeof(ra));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", ra);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reply_anchor_for_event");
    }
    return 0;
}
