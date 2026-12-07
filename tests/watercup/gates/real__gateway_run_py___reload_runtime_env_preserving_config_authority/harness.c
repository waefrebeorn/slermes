/* gate: _reload_runtime_env_preserving_config_authority */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_reload_env_core(int multiplex_active);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reload_runtime_env_preserving_config_authority");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_reload_env_core((json_obj_get(fx, "multiplex") && json_obj_get(fx, "multiplex")->type == JSON_BOOL && json_obj_get(fx, "multiplex")->bool_val ? 1 : 0));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reload_runtime_env_preserving_config_authority");
    }
    return 0;
}
