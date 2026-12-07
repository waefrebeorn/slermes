/* gate: _collect_protected_skill_names */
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
        WCUP_BEGIN("_collect_protected_skill_names");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *exp = json_obj_get(fx, "expected");
            pack[0] = '\0';
            if (exp && exp->type == JSON_ARRAY)
                for (size_t i = 0; i < exp->c.count; i++) {
                    json_t *nv = exp->c.items[i];
                    if (!nv || nv->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, nv->str_val, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_collect_protected_skill_names");
    }
    return 0;
}
