/* gate: _cache_dir_container_mounts */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_mounts_core(int active, int raises, const json_t *mounts, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cache_dir_container_mounts");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cm[4096];
        gw_cache_mounts_core((json_obj_get(fx, "active") && json_obj_get(fx, "active")->type == JSON_BOOL && json_obj_get(fx, "active")->bool_val ? 1 : 0), (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0), json_obj_get(fx, "mounts"), cm, sizeof(cm));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", cm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cache_dir_container_mounts");
    }
    return 0;
}
