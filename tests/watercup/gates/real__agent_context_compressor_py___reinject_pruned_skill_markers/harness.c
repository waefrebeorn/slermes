/* gate: _reinject_pruned_skill_markers */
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
        WCUP_BEGIN("_reinject_pruned_skill_markers");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            const char *summary = (json_obj_get(fx, "summary") && json_obj_get(fx, "summary")->type == JSON_STRING ? json_obj_get(fx, "summary")->str_val : NULL);
            json_t *names = json_obj_get(fx, "skill_names");
            char acc[4096];
            snprintf(acc, sizeof(acc), "%s", summary ? summary : "");
            char missing[4096] = "";
            int nmissing = 0;
            if (names && names->type == JSON_ARRAY)
                for (size_t i = 0; i < names->c.count; i++) {
                    json_t *nv = names->c.items[i];
                    if (!nv || nv->type != JSON_STRING) continue;
                    char marker[1024];
                    snprintf(marker, sizeof(marker), "[SKILL_PRUNED: content lost in compression; reload with skill_view(name='%s')]", nv->str_val);
                    if (!strstr(acc, marker)) {
                        if (nmissing) strncat(missing, "\n", sizeof(missing) - strlen(missing) - 1);
                        strncat(missing, marker, sizeof(missing) - strlen(missing) - 1);
                        nmissing++;
                    }
                }
            if (nmissing) {
                strncat(acc, "\n\n## Pruned Skills\n", sizeof(acc) - strlen(acc) - 1);
                strncat(acc, missing, sizeof(acc) - strlen(acc) - 1);
            }
            snprintf(pack, sizeof(pack), "%s", acc);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reinject_pruned_skill_markers");
    }
    return 0;
}
