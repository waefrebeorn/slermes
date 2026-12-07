/* gate: refresh_systemd_unit_if_needed */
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
        WCUP_BEGIN("refresh_systemd_unit_if_needed");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%d|%d", (json_obj_get(fx, "unit_exists") && json_obj_get(fx, "unit_exists")->type == JSON_BOOL && json_obj_get(fx, "unit_exists")->bool_val ? 1 : 0) && (json_obj_get(fx, "belongs") && json_obj_get(fx, "belongs")->type == JSON_BOOL && json_obj_get(fx, "belongs")->bool_val ? 1 : 0) && (json_obj_get(fx, "is_current") && json_obj_get(fx, "is_current")->type == JSON_BOOL && json_obj_get(fx, "is_current")->bool_val ? 1 : 0) ? 0 : 0, (json_obj_get(fx, "unit_exists") && json_obj_get(fx, "unit_exists")->type == JSON_BOOL && json_obj_get(fx, "unit_exists")->bool_val ? 1 : 0) && (json_obj_get(fx, "belongs") && json_obj_get(fx, "belongs")->type == JSON_BOOL && json_obj_get(fx, "belongs")->bool_val ? 1 : 0) ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("refresh_systemd_unit_if_needed");
    }
    return 0;
}
