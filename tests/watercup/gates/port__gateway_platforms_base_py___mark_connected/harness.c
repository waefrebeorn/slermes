/* gate: BasePlatformAdapter._mark_connected */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_mark_connected_core(int send_path_degraded, const char *listener_base, const char *bound_base, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("BasePlatformAdapter._mark_connected");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mc[512];
        gw_mark_connected_core((json_obj_get(fx, "degraded") && json_obj_get(fx, "degraded")->type == JSON_BOOL && json_obj_get(fx, "degraded")->bool_val ? 1 : 0), (json_obj_get(fx, "listener") && json_obj_get(fx, "listener")->type == JSON_STRING ? json_obj_get(fx, "listener")->str_val : NULL), (json_obj_get(fx, "bound") && json_obj_get(fx, "bound")->type == JSON_STRING ? json_obj_get(fx, "bound")->str_val : NULL), mc, sizeof(mc));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", mc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("BasePlatformAdapter._mark_connected");
    }
    return 0;
}
