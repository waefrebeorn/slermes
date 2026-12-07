/* gate: _print_linger_enable_warning */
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
        WCUP_BEGIN("_print_linger_enable_warning");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            const char *user = (json_obj_get(fx, "username") && json_obj_get(fx, "username")->type == JSON_STRING ? json_obj_get(fx, "username")->str_val : NULL);
            const char *detail = (json_obj_get(fx, "detail") && json_obj_get(fx, "detail")->type == JSON_STRING ? json_obj_get(fx, "detail")->str_val : NULL);
            int system = (json_obj_get(fx, "system") && json_obj_get(fx, "system")->type == JSON_BOOL && json_obj_get(fx, "system")->bool_val ? 1 : 0);
            strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
            if (system) {
                char l1[1024];
                snprintf(l1, sizeof(l1), "\xe2\x9a\xa0 Linger not enabled for %s \xe2\x80\x94 cron and Kanban workers cannot start (no user D-Bus).", user ? user : "");
                strncat(pack, l1, sizeof(pack) - strlen(pack) - 1);
            } else {
                strncat(pack, "\xe2\x9a\xa0 Linger not enabled \xe2\x80\x94 gateway may stop when you close this terminal.", sizeof(pack) - strlen(pack) - 1);
            }
            if (detail && *detail) {
                char l2[1024];
                snprintf(l2, sizeof(l2), "|  Auto-enable failed: %s", detail);
                strncat(pack, l2, sizeof(pack) - strlen(pack) - 1);
            }
            strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
            strncat(pack, system ? "|  Enable it manually:" : "|  On headless servers (VPS, cloud instances) run:", sizeof(pack) - strlen(pack) - 1);
            char l3[1024];
            snprintf(l3, sizeof(l3), "|    sudo loginctl enable-linger %s", user ? user : "");
            strncat(pack, l3, sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|  Then restart the gateway:", sizeof(pack) - strlen(pack) - 1);
            char l4[1024];
            snprintf(l4, sizeof(l4), "|    %ssystemctl %srestart %s.service", system ? "sudo " : "", system ? "" : "--user ", "hermes-gateway");
            strncat(pack, l4, sizeof(pack) - strlen(pack) - 1);
            strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_print_linger_enable_warning");
    }
    return 0;
}
