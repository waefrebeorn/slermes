/* gate: _handle_session_chat */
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
        WCUP_BEGIN("_handle_session_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            if ((json_obj_get(fx, "limited") && json_obj_get(fx, "limited")->type == JSON_BOOL && json_obj_get(fx, "limited")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "LIMITED");
            } else if ((json_obj_get(fx, "prep_err") && json_obj_get(fx, "prep_err")->type == JSON_BOOL && json_obj_get(fx, "prep_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "PREPERR");
            } else if ((json_obj_get(fx, "handed_off") && json_obj_get(fx, "handed_off")->type == JSON_BOOL && json_obj_get(fx, "handed_off")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "HANDOFF");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s", (json_obj_get(fx, "status") && json_obj_get(fx, "status")->type == JSON_STRING ? json_obj_get(fx, "status")->str_val : NULL) ? (json_obj_get(fx, "status") && json_obj_get(fx, "status")->type == JSON_STRING ? json_obj_get(fx, "status")->str_val : NULL) : "ERRSTATUS", (json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL) ? (json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL) : "", (json_obj_get(fx, "final_response") && json_obj_get(fx, "final_response")->type == JSON_STRING ? json_obj_get(fx, "final_response")->str_val : NULL) ? (json_obj_get(fx, "final_response") && json_obj_get(fx, "final_response")->type == JSON_STRING ? json_obj_get(fx, "final_response")->str_val : NULL) : "");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_session_chat");
    }
    return 0;
}
