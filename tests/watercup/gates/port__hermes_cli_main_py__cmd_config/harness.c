/* gate: cmd_config */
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
        WCUP_BEGIN("cmd_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "raise_runtime") && json_obj_get(fx, "raise_runtime")->type == JSON_BOOL && json_obj_get(fx, "raise_runtime")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "exit:1");
            else snprintf(pack, sizeof(pack), "called:%s", (json_obj_get(fx, "subcommand") && json_obj_get(fx, "subcommand")->type == JSON_STRING ? json_obj_get(fx, "subcommand")->str_val : NULL) ? (json_obj_get(fx, "subcommand") && json_obj_get(fx, "subcommand")->type == JSON_STRING ? json_obj_get(fx, "subcommand")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_config");
    }
    return 0;
}
