/* gate: _snapshot_gateway_children */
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
        WCUP_BEGIN("_snapshot_gateway_children");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if ((json_obj_get(fx, "is_windows") && json_obj_get(fx, "is_windows")->type == JSON_BOOL && json_obj_get(fx, "is_windows")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none");
            else {
                json_t *kids = json_obj_get(fx, "children");
                pack[0] = '\0';
                if (kids && kids->type == JSON_ARRAY)
                    for (size_t i = 0; i < kids->c.count; i++) {
                        json_t *kv = kids->c.items[i];
                        if (!kv || kv->type != JSON_NUMBER) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        char seg[32];
                        snprintf(seg, sizeof(seg), "%lld", (long long)kv->num_val);
                        strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                    }
                if (!*pack) snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_snapshot_gateway_children");
    }
    return 0;
}
