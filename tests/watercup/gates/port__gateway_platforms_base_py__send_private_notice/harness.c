/* gate: send_private_notice */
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
        WCUP_BEGIN("send_private_notice");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%s|%s|%s", (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) ? (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) : "", (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL) ? (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL) : "", (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) ? (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) : "", (json_obj_get(fx, "metadata_present") && json_obj_get(fx, "metadata_present")->type == JSON_BOOL && json_obj_get(fx, "metadata_present")->bool_val ? 1 : 0) ? "meta" : "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_private_notice");
    }
    return 0;
}
