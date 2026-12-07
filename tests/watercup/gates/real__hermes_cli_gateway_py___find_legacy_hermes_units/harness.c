/* gate: _find_legacy_hermes_units */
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
        WCUP_BEGIN("_find_legacy_hermes_units");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            if ((json_obj_get(fx, "user_marker") && json_obj_get(fx, "user_marker")->type == JSON_BOOL && json_obj_get(fx, "user_marker")->bool_val ? 1 : 0)) strncat(pack, "hermes.service:False", sizeof(pack) - strlen(pack) - 1);
            if ((json_obj_get(fx, "system_marker") && json_obj_get(fx, "system_marker")->type == JSON_BOOL && json_obj_get(fx, "system_marker")->bool_val ? 1 : 0)) {
                if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "hermes.service:True", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_legacy_hermes_units");
    }
    return 0;
}
