/* gate: _gateway_command_inner */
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
        WCUP_BEGIN("_gateway_command_inner");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *cmd = (json_obj_get(fx, "gateway_command") && json_obj_get(fx, "gateway_command")->type == JSON_STRING ? json_obj_get(fx, "gateway_command")->str_val : NULL);
            int known = (json_obj_get(fx, "known") && json_obj_get(fx, "known")->type == JSON_BOOL && json_obj_get(fx, "known")->bool_val ? 1 : 0);
            if (known && cmd) snprintf(pack, sizeof(pack), "called:%s", cmd);
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_command_inner");
    }
    return 0;
}
