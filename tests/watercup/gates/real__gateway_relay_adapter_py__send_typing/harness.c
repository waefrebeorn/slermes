/* gate: send_typing */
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
        WCUP_BEGIN("send_typing");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "has_transport") && json_obj_get(fx, "has_transport")->type == JSON_BOOL && json_obj_get(fx, "has_transport")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none");
            else {
                const char *phrase = (json_obj_get(fx, "phrase") && json_obj_get(fx, "phrase")->type == JSON_STRING ? json_obj_get(fx, "phrase")->str_val : NULL);
                snprintf(pack, sizeof(pack), "frame:%s|%s", (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) ? (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) : "", phrase && *phrase ? phrase : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_typing");
    }
    return 0;
}
