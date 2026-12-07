/* gate: _bind_api_server_session */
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
        WCUP_BEGIN("_bind_api_server_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "api_server|%s|%s|%s|%s|False|%s|TOKENS", ((json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) ? (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) : ""), ((json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL) ? (json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL) : ""), ((json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL) ? (json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL) : ""), ((json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL) ? (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL) : ""), ((json_obj_get(fx, "session_history_delivery") && json_obj_get(fx, "session_history_delivery")->type == JSON_STRING ? json_obj_get(fx, "session_history_delivery")->str_val : NULL) ? (json_obj_get(fx, "session_history_delivery") && json_obj_get(fx, "session_history_delivery")->type == JSON_STRING ? json_obj_get(fx, "session_history_delivery")->str_val : NULL) : ""));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_bind_api_server_session");
    }
    return 0;
}
