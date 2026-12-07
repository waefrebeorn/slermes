/* gate: _remap_path_for_user */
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
        WCUP_BEGIN("_remap_path_for_user");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *path = (json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL);
            const char *target = (json_obj_get(fx, "target_home") && json_obj_get(fx, "target_home")->type == JSON_STRING ? json_obj_get(fx, "target_home")->str_val : NULL);
            const char *home = "/home/cur";
            const char *p = path ? path : "";
            size_t hl = strlen(home);
            if (p && strncmp(p, home, hl) == 0 && (p[hl] == '/' || p[hl] == '\0'))
                snprintf(pack, sizeof(pack), "%s%s", target ? target : "", p + hl);
            else
                snprintf(pack, sizeof(pack), "%s", p);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_remap_path_for_user");
    }
    return 0;
}
