/* gate: _systemd_service_is_start_limited */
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
        WCUP_BEGIN("_systemd_service_is_start_limited");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s|%s", ((json_obj_get(fx, "limited") && json_obj_get(fx, "limited")->type == JSON_BOOL && json_obj_get(fx, "limited")->bool_val ? 1 : 0) ? "True" : "False"), ((json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? 1 : 0) ? "True" : "False"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_systemd_service_is_start_limited");
    }
    return 0;
}
