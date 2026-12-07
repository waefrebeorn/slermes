/* gate: _load_gateway_config */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_gateway_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        if (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val) {
            snprintf(pack, sizeof(pack), "{}");
        } else {
            json_t *cfg = json_obj_get(fx, "cfg");
            char *d = cfg ? json_dumps_default(cfg) : NULL;
            snprintf(pack, sizeof(pack), "%s", d ? d : "{}");
            free(d);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_load_gateway_config");
    }
    return 0;
}
