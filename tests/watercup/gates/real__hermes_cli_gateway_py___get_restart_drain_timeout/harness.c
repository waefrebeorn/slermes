/* gate: _get_restart_drain_timeout */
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
        WCUP_BEGIN("_get_restart_drain_timeout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *env_raw = (json_obj_get(fx, "env_raw") && json_obj_get(fx, "env_raw")->type == JSON_STRING ? json_obj_get(fx, "env_raw")->str_val : NULL);
            const char *cfg_raw = (json_obj_get(fx, "cfg_raw") && json_obj_get(fx, "cfg_raw")->type == JSON_STRING ? json_obj_get(fx, "cfg_raw")->str_val : NULL);
            const char *use = env_raw && *env_raw ? env_raw : cfg_raw;
            snprintf(pack, sizeof(pack), "%s", use ? use : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_restart_drain_timeout");
    }
    return 0;
}
