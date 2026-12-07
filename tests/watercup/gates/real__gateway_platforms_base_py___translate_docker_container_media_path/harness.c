/* gate: _translate_docker_container_media_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_translate_core(const char *candidate, const json_t *docker_mounts, const json_t *cache_mounts, const json_t *workspace_roots, const json_t *persistent_roots, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_translate_docker_container_media_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char td[4096];
        gw_translate_core((json_obj_get(fx, "candidate") && json_obj_get(fx, "candidate")->type == JSON_STRING ? json_obj_get(fx, "candidate")->str_val : NULL), json_obj_get(fx, "docker"), json_obj_get(fx, "cache"),
            json_obj_get(fx, "ws_roots"), json_obj_get(fx, "persist_roots"), td, sizeof(td));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", td);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_translate_docker_container_media_path");
    }
    return 0;
}
