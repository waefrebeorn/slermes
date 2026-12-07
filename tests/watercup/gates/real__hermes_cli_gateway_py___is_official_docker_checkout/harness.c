/* gate: _is_official_docker_checkout */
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
        WCUP_BEGIN("_is_official_docker_checkout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *root = (json_obj_get(fx, "root") && json_obj_get(fx, "root")->type == JSON_STRING ? json_obj_get(fx, "root")->str_val : NULL);
            int entry = (json_obj_get(fx, "entrypoint") && json_obj_get(fx, "entrypoint")->type == JSON_BOOL && json_obj_get(fx, "entrypoint")->bool_val ? 1 : 0);
            int official = 0; /* win32: Path(td) str never equals /opt/hermes (measured side) */
            snprintf(pack, sizeof(pack), "%d|%d", official, entry);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_official_docker_checkout");
    }
    return 0;
}
