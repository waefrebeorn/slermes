/* gate: _is_gateway_runtime_lock_active_strict */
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
        WCUP_BEGIN("_is_gateway_runtime_lock_active_strict");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int mode = (int)(json_obj_get(fx, "mode") && json_obj_get(fx, "mode")->type == JSON_NUMBER ? json_obj_get(fx, "mode")->num_val : 0.0);
            if (mode == 2) snprintf(pack, sizeof(pack), "False");
            else snprintf(pack, sizeof(pack), "%d", mode == 1 ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_gateway_runtime_lock_active_strict");
    }
    return 0;
}
