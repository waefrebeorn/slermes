/* gate: _print_system_scope_remediation */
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
        WCUP_BEGIN("_print_system_scope_remediation");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            const char *action = (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL);
            char cap[256];
            snprintf(cap, sizeof(cap), "%s", action ? action : "");
            if (*cap) cap[0] = (char)toupper((unsigned char)cap[0]);
            char l1[1024];
            snprintf(l1, sizeof(l1), "Gateway is installed as a system-wide service \xe2\x80\x94 %s requires root.", action ? action : "");
            strncat(pack, l1, sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|  Options:", sizeof(pack) - strlen(pack) - 1);
            char l3[1024];
            snprintf(l3, sizeof(l3), "|    1. %s it this time:", cap);
            strncat(pack, l3, sizeof(pack) - strlen(pack) - 1);
            char l4[1024];
            snprintf(l4, sizeof(l4), "|         sudo systemctl %s %s", action ? action : "", "hermes-gateway");
            strncat(pack, l4, sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|    2. Switch to a per-user service (recommended for personal use):", sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|         sudo slermes gateway uninstall --system", sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|         slermes gateway install", sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|         slermes gateway start", sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_print_system_scope_remediation");
    }
    return 0;
}
