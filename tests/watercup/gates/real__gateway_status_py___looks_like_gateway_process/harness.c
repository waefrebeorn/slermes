/* gate: _looks_like_gateway_process */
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
        WCUP_BEGIN("_looks_like_gateway_process");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *cmd = (json_obj_get(fx, "cmdline") && json_obj_get(fx, "cmdline")->type == JSON_STRING ? json_obj_get(fx, "cmdline")->str_val : NULL);
            int out = cmd && *cmd && (strstr(cmd, "gateway run") || strstr(cmd, "gateway/run.py") || strstr(cmd, "-m gateway.run"));
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_gateway_process");
    }
    return 0;
}
