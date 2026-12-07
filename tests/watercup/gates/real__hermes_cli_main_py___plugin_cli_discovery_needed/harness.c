/* gate: _plugin_cli_discovery_needed */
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
        WCUP_BEGIN("_plugin_cli_discovery_needed");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *first = (json_obj_get(fx, "first") && json_obj_get(fx, "first")->type == JSON_STRING ? json_obj_get(fx, "first")->str_val : NULL);
            int builtin = (json_obj_get(fx, "is_builtin") && json_obj_get(fx, "is_builtin")->type == JSON_BOOL && json_obj_get(fx, "is_builtin")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", (first && *first && !builtin) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_plugin_cli_discovery_needed");
    }
    return 0;
}
