/* gate: _sessions_map */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_sessions_map_core(int has_sessions, long long size, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sessions_map");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sm[128];
        json_t *sv = fx ? json_obj_get(fx, "size") : NULL;
        gw_sessions_map_core(json_obj_get(fx, "has") && json_obj_get(fx, "has")->type == JSON_BOOL && json_obj_get(fx, "has")->bool_val ? 1 : 0,
                             sv && sv->type == JSON_NUMBER ? (long long)sv->num_val : 0, sm, sizeof(sm));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", sm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sessions_map");
    }
    return 0;
}
