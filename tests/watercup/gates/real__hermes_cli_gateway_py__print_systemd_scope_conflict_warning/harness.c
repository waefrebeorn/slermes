/* gate: print_systemd_scope_conflict_warning */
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
        WCUP_BEGIN("print_systemd_scope_conflict_warning");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *scopes = json_obj_get(fx, "scopes");
            int n = (scopes && scopes->type == JSON_ARRAY) ? (int)scopes->c.count : 0;
            if (n >= 2) {
                char joined[256] = "";
                for (int i = 0; i < n; i++) {
                    json_t *sv = scopes->c.items[i];
                    if (i) strncat(joined, " + ", sizeof(joined) - strlen(joined) - 1);
                    if (sv && sv->type == JSON_STRING) strncat(joined, sv->str_val, sizeof(joined) - strlen(joined) - 1);
                }
                char l1[1024];
                snprintf(l1, sizeof(l1), "Both user and system gateway services are installed (%s).", joined);
                strncat(pack, l1, sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|  This is confusing and can make start/stop/status behavior ambiguous.", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|  Default gateway commands target the user service unless you pass --system.", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|  Keep one of these:", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|    slermes gateway uninstall", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|    sudo slermes gateway uninstall --system", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("print_systemd_scope_conflict_warning");
    }
    return 0;
}
