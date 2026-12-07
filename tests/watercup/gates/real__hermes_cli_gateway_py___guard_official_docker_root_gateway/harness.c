/* gate: _guard_official_docker_root_gateway */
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
        WCUP_BEGIN("_guard_official_docker_root_gateway");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int euid0 = (json_obj_get(fx, "euid0") && json_obj_get(fx, "euid0")->type == JSON_BOOL && json_obj_get(fx, "euid0")->bool_val ? 1 : 0);
            int truthy = (json_obj_get(fx, "truthy") && json_obj_get(fx, "truthy")->type == JSON_BOOL && json_obj_get(fx, "truthy")->bool_val ? 1 : 0);
            int official = (json_obj_get(fx, "official") && json_obj_get(fx, "official")->type == JSON_BOOL && json_obj_get(fx, "official")->bool_val ? 1 : 0);
            if (!euid0 || truthy || !official) snprintf(pack, sizeof(pack), "ok");
            else snprintf(pack, sizeof(pack), "exit:1");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_guard_official_docker_root_gateway");
    }
    return 0;
}
