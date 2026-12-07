/* gate: _validated_scoped_lock_gateway_owner */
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
        WCUP_BEGIN("_validated_scoped_lock_gateway_owner");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "looks_gateway") && json_obj_get(fx, "looks_gateway")->type == JSON_BOOL && json_obj_get(fx, "looks_gateway")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none|looks");
            else if (!(json_obj_get(fx, "pid_ok") && json_obj_get(fx, "pid_ok")->type == JSON_BOOL && json_obj_get(fx, "pid_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none|looks,pid");
            else snprintf(pack, sizeof(pack), "none|looks,pid,start");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validated_scoped_lock_gateway_owner");
    }
    return 0;
}
