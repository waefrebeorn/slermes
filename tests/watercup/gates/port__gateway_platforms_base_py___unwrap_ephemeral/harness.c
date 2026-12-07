/* gate: _unwrap_ephemeral */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_unwrap_ephemeral_core(int is_ephemeral, long long ttl_resolved, int delete_overridden);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_unwrap_ephemeral");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_unwrap_ephemeral_core((json_obj_get(fx, "is_eph") && json_obj_get(fx, "is_eph")->type == JSON_BOOL && json_obj_get(fx, "is_eph")->bool_val ? 1 : 0), (long long)(json_obj_get(fx, "ttl") && json_obj_get(fx, "ttl")->type == JSON_NUMBER ? json_obj_get(fx, "ttl")->num_val : 0.0), (json_obj_get(fx, "delete_overridden") && json_obj_get(fx, "delete_overridden")->type == JSON_BOOL && json_obj_get(fx, "delete_overridden")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_unwrap_ephemeral");
    }
    return 0;
}
