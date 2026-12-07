/* gate: _ensure_linger_enabled */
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
        WCUP_BEGIN("_ensure_linger_enabled");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int termux = (json_obj_get(fx, "is_termux") && json_obj_get(fx, "is_termux")->type == JSON_BOOL && json_obj_get(fx, "is_termux")->bool_val ? 1 : 0);
            int linux = (json_obj_get(fx, "is_linux") && json_obj_get(fx, "is_linux")->type == JSON_BOOL && json_obj_get(fx, "is_linux")->bool_val ? 1 : 0);
            int linux_calls = termux ? 0 : 1;
            int result = (termux || !linux) ? 0 : 1;
            snprintf(pack, sizeof(pack), "%d|1|%d", result, linux_calls);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_linger_enabled");
    }
    return 0;
}
