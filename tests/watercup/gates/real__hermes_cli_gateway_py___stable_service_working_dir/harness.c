/* gate: _stable_service_working_dir */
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
        WCUP_BEGIN("_stable_service_working_dir");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *home = (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL);
            const char *root = (json_obj_get(fx, "project_root") && json_obj_get(fx, "project_root")->type == JSON_STRING ? json_obj_get(fx, "project_root")->str_val : NULL);
            if (home && *home && (json_obj_get(fx, "home_is_dir") && json_obj_get(fx, "home_is_dir")->type == JSON_BOOL && json_obj_get(fx, "home_is_dir")->bool_val ? 1 : 0))
                snprintf(pack, sizeof(pack), "HOME");
            else
                snprintf(pack, sizeof(pack), "%s", root ? root : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stable_service_working_dir");
    }
    return 0;
}
