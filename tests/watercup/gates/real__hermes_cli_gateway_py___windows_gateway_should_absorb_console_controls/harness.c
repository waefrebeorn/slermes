/* gate: _windows_gateway_should_absorb_console_controls */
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
        WCUP_BEGIN("_windows_gateway_should_absorb_console_controls");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int r = 0;
            if ((json_obj_get(fx, "is_windows") && json_obj_get(fx, "is_windows")->type == JSON_BOOL && json_obj_get(fx, "is_windows")->bool_val ? 1 : 0))
                r = (json_obj_get(fx, "detached_env") && json_obj_get(fx, "detached_env")->type == JSON_BOOL && json_obj_get(fx, "detached_env")->bool_val ? 1 : 0) || !((json_obj_get(fx, "stdin_tty") && json_obj_get(fx, "stdin_tty")->type == JSON_BOOL && json_obj_get(fx, "stdin_tty")->bool_val ? 1 : 0));
            snprintf(pack, sizeof(pack), "%d", r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_windows_gateway_should_absorb_console_controls");
    }
    return 0;
}
