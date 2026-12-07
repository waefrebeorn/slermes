/* gate: send_for_platform */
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
        WCUP_BEGIN("send_for_platform");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *plat = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            if (!(json_obj_get(fx, "fronts") && json_obj_get(fx, "fronts")->type == JSON_BOOL && json_obj_get(fx, "fronts")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False|relay does not front platform %s", plat ? plat : "");
            else snprintf(pack, sizeof(pack), "True|m9");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_for_platform");
    }
    return 0;
}
