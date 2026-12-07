/* gate: _prepare_agent_startup */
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
        WCUP_BEGIN("_prepare_agent_startup");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int bypass = (json_obj_get(fx, "is_bypass") && json_obj_get(fx, "is_bypass")->type == JSON_BOOL && json_obj_get(fx, "is_bypass")->bool_val ? 1 : 0);
            int yolo = (json_obj_get(fx, "yolo") && json_obj_get(fx, "yolo")->type == JSON_BOOL && json_obj_get(fx, "yolo")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%s|%s", bypass ? "bypass" : "discover", yolo ? "1" : "-");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prepare_agent_startup");
    }
    return 0;
}
