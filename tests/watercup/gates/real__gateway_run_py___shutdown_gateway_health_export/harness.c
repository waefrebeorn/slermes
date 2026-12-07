/* gate: _shutdown_gateway_health_export */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_health_shutdown_core(int has_runtime, int raises);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_shutdown_gateway_health_export");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_health_shutdown_core((json_obj_get(fx, "has_runtime") && json_obj_get(fx, "has_runtime")->type == JSON_BOOL && json_obj_get(fx, "has_runtime")->bool_val ? 1 : 0), (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_shutdown_gateway_health_export");
    }
    return 0;
}
