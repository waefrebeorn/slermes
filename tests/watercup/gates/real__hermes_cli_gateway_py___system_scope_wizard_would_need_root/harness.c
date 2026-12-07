/* gate: _system_scope_wizard_would_need_root */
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
        WCUP_BEGIN("_system_scope_wizard_would_need_root");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "is_root") && json_obj_get(fx, "is_root")->type == JSON_BOOL && json_obj_get(fx, "is_root")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False");
            else snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "selected_system") && json_obj_get(fx, "selected_system")->type == JSON_BOOL && json_obj_get(fx, "selected_system")->bool_val ? 1 : 0) ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_system_scope_wizard_would_need_root");
    }
    return 0;
}
