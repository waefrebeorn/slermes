/* gate: _select_cached_agent_history */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_select_cached_core(int live_is_list, long long live_len, long long persisted_len, int has_real_row);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_select_cached_agent_history");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *live = fx ? json_obj_get(fx, "live") : NULL;
        json_t *pers = fx ? json_obj_get(fx, "persisted") : NULL;
        int r = gw_select_cached_core(live && live->type == JSON_ARRAY ? 1 : 0,
            live && live->type == JSON_ARRAY ? (long long)live->c.count : 0,
            pers && pers->type == JSON_ARRAY ? (long long)pers->c.count : 0,
            json_obj_get(fx, "has_real") && json_obj_get(fx, "has_real")->type == JSON_BOOL && json_obj_get(fx, "has_real")->bool_val ? 1 : 0);
        char pack[4096];
        if (r && live) {
            char *d = json_dumps_default(live);
            snprintf(pack, sizeof(pack), "%s", d ? d : "null");
            free(d);
        } else if (pers) {
            char *d = json_dumps_default(pers);
            snprintf(pack, sizeof(pack), "%s", d ? d : "null");
            free(d);
        } else {
            snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_select_cached_agent_history");
    }
    return 0;
}
