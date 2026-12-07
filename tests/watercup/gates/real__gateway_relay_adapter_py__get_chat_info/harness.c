/* gate: get_chat_info */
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
        WCUP_BEGIN("get_chat_info");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *chat = (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL);
            if (!(json_obj_get(fx, "has_transport") && json_obj_get(fx, "has_transport")->type == JSON_BOOL && json_obj_get(fx, "has_transport")->bool_val ? 1 : 0) || !(json_obj_get(fx, "supports_op") && json_obj_get(fx, "supports_op")->type == JSON_BOOL && json_obj_get(fx, "supports_op")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "%s|dm", chat ? chat : "");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "remote_name") && json_obj_get(fx, "remote_name")->type == JSON_STRING ? json_obj_get(fx, "remote_name")->str_val : NULL) ? (json_obj_get(fx, "remote_name") && json_obj_get(fx, "remote_name")->type == JSON_STRING ? json_obj_get(fx, "remote_name")->str_val : NULL) : "", (json_obj_get(fx, "remote_type") && json_obj_get(fx, "remote_type")->type == JSON_STRING ? json_obj_get(fx, "remote_type")->str_val : NULL) ? (json_obj_get(fx, "remote_type") && json_obj_get(fx, "remote_type")->type == JSON_STRING ? json_obj_get(fx, "remote_type")->str_val : NULL) : "");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_chat_info");
    }
    return 0;
}
