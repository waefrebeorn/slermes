/* gate: _has_any_provider_configured */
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
        WCUP_BEGIN("_has_any_provider_configured");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *model = (json_obj_get(fx, "model_name") && json_obj_get(fx, "model_name")->type == JSON_STRING ? json_obj_get(fx, "model_name")->str_val : NULL);
            int out = (json_obj_get(fx, "env_has_key") && json_obj_get(fx, "env_has_key")->type == JSON_BOOL && json_obj_get(fx, "env_has_key")->bool_val ? 1 : 0) || (model && *model && strcmp(model, "def-model") != 0);
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_has_any_provider_configured");
    }
    return 0;
}
