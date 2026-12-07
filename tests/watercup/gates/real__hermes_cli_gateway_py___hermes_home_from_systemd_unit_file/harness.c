/* gate: _hermes_home_from_systemd_unit_file */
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
        WCUP_BEGIN("_hermes_home_from_systemd_unit_file");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *pinned = (json_obj_get(fx, "pinned") && json_obj_get(fx, "pinned")->type == JSON_STRING ? json_obj_get(fx, "pinned")->str_val : NULL);
            snprintf(pack, sizeof(pack), "%s|%s", pinned ? pinned : "none", (json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? "True" : "False"));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hermes_home_from_systemd_unit_file");
    }
    return 0;
}
