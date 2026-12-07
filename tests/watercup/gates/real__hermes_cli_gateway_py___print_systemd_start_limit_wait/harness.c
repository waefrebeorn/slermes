/* gate: _print_systemd_start_limit_wait */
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
        WCUP_BEGIN("_print_systemd_start_limit_wait");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            int system = (json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? 1 : 0);
            const char *sudo = "";
            const char *scope_flag = "";
            const char *user_flag = "--user ";
            if (system) { sudo = "sudo "; user_flag = ""; scope_flag = " --system"; }
            char l1[1024];
            snprintf(l1, sizeof(l1), "\xe2\x8f\xb3 %s service is temporarily rate-limited by systemd.", system ? "System" : "User");
            strncat(pack, l1, sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|  systemd is refusing another immediate start after repeated exits.", sizeof(pack) - strlen(pack) - 1);
            char l3[1024];
            snprintf(l3, sizeof(l3), "|  Wait for the start-limit window to expire, then run: %sslermes gateway restart%s", sudo, scope_flag);
            strncat(pack, l3, sizeof(pack) - strlen(pack) - 1);
            char l4[1024];
            snprintf(l4, sizeof(l4), "|  Or clear the failed state manually: systemctl %sreset-failed %s", user_flag, "hermes-gateway");
            strncat(pack, l4, sizeof(pack) - strlen(pack) - 1);
            char l5[1024];
            snprintf(l5, sizeof(l5), "|  Check logs: journalctl %s-u %s -l --since '5 min ago'", user_flag, "hermes-gateway");
            strncat(pack, l5, sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_print_systemd_start_limit_wait");
    }
    return 0;
}
