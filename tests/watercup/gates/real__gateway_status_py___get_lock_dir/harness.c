/* gate: _get_lock_dir */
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
        WCUP_BEGIN("_get_lock_dir");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *override_dir = (json_obj_get(fx, "override") && json_obj_get(fx, "override")->type == JSON_STRING ? json_obj_get(fx, "override")->str_val : NULL);
            const char *xdg = (json_obj_get(fx, "xdg_state_home") && json_obj_get(fx, "xdg_state_home")->type == JSON_STRING ? json_obj_get(fx, "xdg_state_home")->str_val : NULL);
            const char *home = (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL);
            if (override_dir && *override_dir) snprintf(pack, sizeof(pack), "%s", override_dir);
            else if (xdg && xdg[0] == '/') snprintf(pack, sizeof(pack), "%s/hermes/gateway-locks", xdg);
            else snprintf(pack, sizeof(pack), "%s/.local/state/hermes/gateway-locks", home ? home : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_lock_dir");
    }
    return 0;
}
