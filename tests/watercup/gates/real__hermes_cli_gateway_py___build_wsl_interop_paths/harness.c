/* gate: _build_wsl_interop_paths */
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
        WCUP_BEGIN("_build_wsl_interop_paths");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            if ((json_obj_get(fx, "is_wsl") && json_obj_get(fx, "is_wsl")->type == JSON_BOOL && json_obj_get(fx, "is_wsl")->bool_val ? 1 : 0)) {
                strcpy(pack, "/mnt/c/WINDOWS/System32");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_wsl_interop_paths");
    }
    return 0;
}
