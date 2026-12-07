/* gate: _strict_path_exists */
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
        WCUP_BEGIN("_strict_path_exists");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int mode = (int)(json_obj_get(fx, "mode") && json_obj_get(fx, "mode")->type == JSON_NUMBER ? json_obj_get(fx, "mode")->num_val : 0.0);
            if (mode == 1) snprintf(pack, sizeof(pack), "True");
            else if (mode == 2) snprintf(pack, sizeof(pack), "raise:RuntimeError");
            else snprintf(pack, sizeof(pack), "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strict_path_exists");
    }
    return 0;
}
