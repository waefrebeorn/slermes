/* gate: _warn_unresolved_docker_media */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_warn_core(int quiet, int docker_active);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_warn_unresolved_docker_media");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_warn_core((json_obj_get(fx, "quiet") && json_obj_get(fx, "quiet")->type == JSON_BOOL && json_obj_get(fx, "quiet")->bool_val ? 1 : 0), (json_obj_get(fx, "docker_active") && json_obj_get(fx, "docker_active")->type == JSON_BOOL && json_obj_get(fx, "docker_active")->bool_val ? 1 : 0));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_warn_unresolved_docker_media");
    }
    return 0;
}
