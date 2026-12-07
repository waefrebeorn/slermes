/* gate: acquire_gateway_runtime_lock */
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
        WCUP_BEGIN("acquire_gateway_runtime_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
            snprintf(pack, sizeof(pack), "%s|%d", (json_obj_get(fx, "reserve_ok") && json_obj_get(fx, "reserve_ok")->type == JSON_BOOL && json_obj_get(fx, "reserve_ok")->bool_val ? "True" : "False"), 1);
        WCUP_VALSTR(pack);
        fprintf(stderr, "PACK=%s\n", pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("acquire_gateway_runtime_lock");
    }
    return 0;
}
