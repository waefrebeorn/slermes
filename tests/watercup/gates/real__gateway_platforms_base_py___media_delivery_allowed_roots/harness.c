/* gate: _media_delivery_allowed_roots */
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
        WCUP_BEGIN("_media_delivery_allowed_roots");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            const char *lists[4];
            json_t *arrs[4];
            lists[0] = "safe"; lists[1] = "profile"; lists[2] = "kanban"; lists[3] = "operator";
            arrs[0] = json_obj_get(fx, "safe_roots");
            arrs[1] = json_obj_get(fx, "profile_roots");
            arrs[2] = json_obj_get(fx, "kanban_roots");
            arrs[3] = json_obj_get(fx, "operator_roots");
            for (int li = 0; li < 4; li++) {
                json_t *a = arrs[li];
                if (!a || a->type != JSON_ARRAY) continue;
                for (size_t i = 0; i < a->c.count; i++) {
                    json_t *it = a->c.items[i];
                    if (!it || it->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, it->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_media_delivery_allowed_roots");
    }
    return 0;
}
