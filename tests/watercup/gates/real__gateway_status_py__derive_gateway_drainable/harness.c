/* gate: derive_gateway_drainable */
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
        WCUP_BEGIN("derive_gateway_drainable");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *st = (json_obj_get(fx, "gateway_state") && json_obj_get(fx, "gateway_state")->type == JSON_STRING ? json_obj_get(fx, "gateway_state")->str_val : NULL);
            int ok = (json_obj_get(fx, "gateway_running") && json_obj_get(fx, "gateway_running")->type == JSON_BOOL && json_obj_get(fx, "gateway_running")->bool_val ? 1 : 0) && st && (!strcmp(st, "running") || !strcmp(st, "degraded"));
            snprintf(pack, sizeof(pack), "%d", ok ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("derive_gateway_drainable");
    }
    return 0;
}
