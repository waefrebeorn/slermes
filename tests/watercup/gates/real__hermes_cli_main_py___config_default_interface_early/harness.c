/* gate: _config_default_interface_early */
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
        WCUP_BEGIN("_config_default_interface_early");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if (!(json_obj_get(fx, "config_exists") && json_obj_get(fx, "config_exists")->type == JSON_BOOL && json_obj_get(fx, "config_exists")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "cli");
            else snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "interface") && json_obj_get(fx, "interface")->type == JSON_STRING ? json_obj_get(fx, "interface")->str_val : NULL) ? (json_obj_get(fx, "interface") && json_obj_get(fx, "interface")->type == JSON_STRING ? json_obj_get(fx, "interface")->str_val : NULL) : "cli");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_config_default_interface_early");
    }
    return 0;
}
