/* gate: _all_platforms */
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
        WCUP_BEGIN("_all_platforms");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *plats = json_obj_get(fx, "platforms");
            if (plats && plats->type == JSON_ARRAY)
                for (size_t i = 0; i < plats->c.count; i++) {
                    json_t *p = plats->c.items[i];
                    if (!p || p->type != JSON_OBJECT) continue;
                    json_t *kv = json_obj_get(p, "key");
                    if (!kv || kv->type != JSON_STRING) continue;
                    if (strcmp(kv->str_val, "matrix") == 0) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, kv->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            if ((json_obj_get(fx, "catalog") && json_obj_get(fx, "catalog")->type == JSON_BOOL && json_obj_get(fx, "catalog")->bool_val ? 1 : 0)) {
                json_t *extra = json_obj_get(fx, "catalog_extra");
                if (extra && extra->type == JSON_ARRAY)
                    for (size_t i = 0; i < extra->c.count; i++) {
                        json_t *ev = extra->c.items[i];
                        if (!ev || ev->type != JSON_STRING) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, ev->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_all_platforms");
    }
    return 0;
}
