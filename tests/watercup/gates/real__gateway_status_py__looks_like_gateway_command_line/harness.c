/* gate: looks_like_gateway_command_line */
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
        WCUP_BEGIN("looks_like_gateway_command_line");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *cmd = (json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL);
            int run = 0;
            if (cmd) {
                char buf[1024];
                snprintf(buf, sizeof(buf), "%s", cmd);
                for (char *p = buf; *p; p++) *p = (char)tolower((unsigned char)*p);
                for (char *p = buf; *p; p++) if (*p == '\\') *p = '/';
                run = strstr(buf, "gateway/run.py") || strstr(buf, "-m gateway.run") || (strstr(buf, "hermes_cli.main") && strstr(buf, "gateway run")) || strstr(buf, "hermes gateway run");
            }
            snprintf(pack, sizeof(pack), "%d", run ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("looks_like_gateway_command_line");
    }
    return 0;
}
