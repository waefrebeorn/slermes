/* gate: _is_tui_chat_launch */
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
        WCUP_BEGIN("_is_tui_chat_launch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int out = 0;
            if (!(json_obj_get(fx, "bypass") && json_obj_get(fx, "bypass")->type == JSON_BOOL && json_obj_get(fx, "bypass")->bool_val ? 1 : 0)) {
                if ((json_obj_get(fx, "tui_flag") && json_obj_get(fx, "tui_flag")->type == JSON_BOOL && json_obj_get(fx, "tui_flag")->bool_val ? 1 : 0) || (json_obj_get(fx, "env_tui") && json_obj_get(fx, "env_tui")->type == JSON_BOOL && json_obj_get(fx, "env_tui")->bool_val ? 1 : 0)) out = 1;
                else if (!((json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL) && strcmp((json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL), "chat") != 0)) out = (json_obj_get(fx, "resolve_use_tui") && json_obj_get(fx, "resolve_use_tui")->type == JSON_BOOL && json_obj_get(fx, "resolve_use_tui")->bool_val ? 1 : 0);
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_tui_chat_launch");
    }
    return 0;
}
