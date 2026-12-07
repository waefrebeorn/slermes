/* gate: cmd_security */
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
        WCUP_BEGIN("cmd_security");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *sub = (json_obj_get(fx, "security_command") && json_obj_get(fx, "security_command")->type == JSON_STRING ? json_obj_get(fx, "security_command")->str_val : NULL);
            if (!sub || !*sub || strcmp(sub, "audit") == 0) snprintf(pack, sizeof(pack), "exit:%lld", (long long)(json_obj_get(fx, "audit_code") && json_obj_get(fx, "audit_code")->type == JSON_NUMBER ? json_obj_get(fx, "audit_code")->num_val : 0.0));
            else snprintf(pack, sizeof(pack), "exit:2|unknown security subcommand: %s", sub);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_security");
    }
    return 0;
}
