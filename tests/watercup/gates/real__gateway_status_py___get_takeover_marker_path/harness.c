/* gate: _get_takeover_marker_path */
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
        WCUP_BEGIN("_get_takeover_marker_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *arg = (json_obj_get(fx, "hermes_home_arg") && json_obj_get(fx, "hermes_home_arg")->type == JSON_STRING ? json_obj_get(fx, "hermes_home_arg")->str_val : NULL);
            const char *home = (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL);
            const char *use = (arg && *arg) ? arg : home;
            snprintf(pack, sizeof(pack), "%s/.gateway-takeover.json", use ? use : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_takeover_marker_path");
    }
    return 0;
}
