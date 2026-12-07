/* gate: _busy_profile_name_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_busy_profile_core(int multiplex, const char *source_profile, int resolver_raises, const char *resolved, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_busy_profile_name_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char bp[512];
        gw_busy_profile_core((json_obj_get(fx, "multiplex") && json_obj_get(fx, "multiplex")->type == JSON_BOOL && json_obj_get(fx, "multiplex")->bool_val ? 1 : 0), (json_obj_get(fx, "source_profile") && json_obj_get(fx, "source_profile")->type == JSON_STRING ? json_obj_get(fx, "source_profile")->str_val : NULL), (json_obj_get(fx, "resolver_raises") && json_obj_get(fx, "resolver_raises")->type == JSON_BOOL && json_obj_get(fx, "resolver_raises")->bool_val ? 1 : 0), (json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL), bp, sizeof(bp));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", bp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_busy_profile_name_for_source");
    }
    return 0;
}
