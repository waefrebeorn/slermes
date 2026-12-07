/* gate: _suppress_mouse_residue_early */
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
        WCUP_BEGIN("_suppress_mouse_residue_early");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int wrote = !(json_obj_get(fx, "disabled_env") && json_obj_get(fx, "disabled_env")->type == JSON_BOOL && json_obj_get(fx, "disabled_env")->bool_val ? 1 : 0) && (json_obj_get(fx, "wants_tui") && json_obj_get(fx, "wants_tui")->type == JSON_BOOL && json_obj_get(fx, "wants_tui")->bool_val ? 1 : 0) && (json_obj_get(fx, "stdout_tty") && json_obj_get(fx, "stdout_tty")->type == JSON_BOOL && json_obj_get(fx, "stdout_tty")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", wrote ? 77 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_suppress_mouse_residue_early");
    }
    return 0;
}
