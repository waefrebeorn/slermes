/* gate: _wants_tui_early */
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
        WCUP_BEGIN("_wants_tui_early");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *argv = json_obj_get(fx, "argv");
            int has_cli = 0, has_tui = 0;
            if (argv && argv->type == JSON_ARRAY)
                for (size_t i = 0; i < argv->c.count; i++) {
                    json_t *av = argv->c.items[i];
                    if (!av || av->type != JSON_STRING) continue;
                    if (!strcmp(av->str_val, "--cli")) has_cli = 1;
                    if (!strcmp(av->str_val, "--tui") || !strcmp(av->str_val, "--native") || !strcmp(av->str_val, "--tui-native")) has_tui = 1;
                }
            int out;
            if (has_cli) out = 0;
            else if ((json_obj_get(fx, "env_tui") && json_obj_get(fx, "env_tui")->type == JSON_BOOL && json_obj_get(fx, "env_tui")->bool_val ? 1 : 0) || has_tui) out = 1;
            else if (!((json_obj_get(fx, "stdin_tty") && json_obj_get(fx, "stdin_tty")->type == JSON_BOOL && json_obj_get(fx, "stdin_tty")->bool_val ? 1 : 0) && (json_obj_get(fx, "stdout_tty") && json_obj_get(fx, "stdout_tty")->type == JSON_BOOL && json_obj_get(fx, "stdout_tty")->bool_val ? 1 : 0))) out = 0;
            else out = (json_obj_get(fx, "config_tui") && json_obj_get(fx, "config_tui")->type == JSON_BOOL && json_obj_get(fx, "config_tui")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wants_tui_early");
    }
    return 0;
}
