/* gate: _session_chat_user_message */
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
        WCUP_BEGIN("_session_chat_user_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            int has_payload = (json_obj_get(fx, "has_payload") && json_obj_get(fx, "has_payload")->type == JSON_BOOL && json_obj_get(fx, "has_payload")->bool_val) ? 1 : 0;
            int raises = (json_obj_get(fx, "normalize_raises") && json_obj_get(fx, "normalize_raises")->type == JSON_BOOL && json_obj_get(fx, "normalize_raises")->bool_val) ? 1 : 0;
            json_t *nv = json_obj_get(fx, "normalized");
            const char *norm = (nv && nv->type == JSON_STRING) ? nv->str_val : "";
            if (!has_payload) snprintf(pack, sizeof(pack), "none|missing_message");
            else if (raises) snprintf(pack, sizeof(pack), "none|mmerror:bad:part");
            else snprintf(pack, sizeof(pack), "%s|none", norm);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_chat_user_message");
    }
    return 0;
}
