/* gate: _inbound_dedupe_key */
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
        WCUP_BEGIN("_inbound_dedupe_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *plat = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            const char *chat = (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL);
            const char *mid = (json_obj_get(fx, "message_id") && json_obj_get(fx, "message_id")->type == JSON_STRING ? json_obj_get(fx, "message_id")->str_val : NULL);
            if (!mid || !*mid || !chat || !*chat) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "%s:%s:%s", plat ? plat : "", chat, mid);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_inbound_dedupe_key");
    }
    return 0;
}
