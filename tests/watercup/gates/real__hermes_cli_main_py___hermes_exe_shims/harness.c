/* gate: _hermes_exe_shims */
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
#include <stdint.h>
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_hermes_exe_shims");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            if ((json_obj_get(fx, "is_windows") && json_obj_get(fx, "is_windows")->type == JSON_BOOL && json_obj_get(fx, "is_windows")->bool_val ? 1 : 0)) {
                json_t *names = json_obj_get(fx, "names");
                int has_gw = 0;
                if (names && names->type == JSON_ARRAY)
                    for (size_t i = 0; i < names->c.count; i++) {
                        json_t *nv = names->c.items[i];
                        if (!nv || nv->type != JSON_STRING) continue;
                        if (!strcmp(nv->str_val, "hermes-gateway")) has_gw = 1;
                    }
                if (names && names->type == JSON_ARRAY)
                    for (size_t i = 0; i < names->c.count; i++) {
                        json_t *nv = names->c.items[i];
                        if (!nv || nv->type != JSON_STRING) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, nv->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                if (!has_gw) {
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "hermes-gateway", sizeof(pack) - strlen(pack) - 1);
                }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hermes_exe_shims");
    }
    return 0;
}
