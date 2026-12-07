/* gate: _sync_hermes_home_from_systemd_unit */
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
        WCUP_BEGIN("_sync_hermes_home_from_systemd_unit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *env_home = (json_obj_get(fx, "env_home") && json_obj_get(fx, "env_home")->type == JSON_STRING ? json_obj_get(fx, "env_home")->str_val : NULL);
            const char *unit_home = (json_obj_get(fx, "unit_home") && json_obj_get(fx, "unit_home")->type == JSON_STRING ? json_obj_get(fx, "unit_home")->str_val : NULL);
            const char *show_home = (json_obj_get(fx, "show_home") && json_obj_get(fx, "show_home")->type == JSON_STRING ? json_obj_get(fx, "show_home")->str_val : NULL);
            const char *result = env_home ? env_home : "";
            if ((json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? 1 : 0)) {
                const char *uh = unit_home && *unit_home ? unit_home : show_home;
                if (uh && *uh && strcmp(result, uh) != 0) result = uh;
            }
            snprintf(pack, sizeof(pack), "%s", result);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sync_hermes_home_from_systemd_unit");
    }
    return 0;
}
