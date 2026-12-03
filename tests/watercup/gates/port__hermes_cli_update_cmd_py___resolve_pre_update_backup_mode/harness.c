/* gate: port__hermes_cli_update_cmd_py___resolve_pre_update_backup_mode
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_resolve_pre_update_backup_mode" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\update_cmd.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * uc_resolve_pre_update_backup_mode(bool no_backup, bool backup,
                                               const char *raw_config_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _resolve_pre_update_backup_mode <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a2 = strcmp(argv[2 + (idx + 2) % n], "NULL") ? argv[2 + (idx + 2) % n] : NULL;
        WCUP_BEGIN("_resolve_pre_update_backup_mode");
        char *r = uc_resolve_pre_update_backup_mode((strtol(argv[i], NULL, 10) != 0), (strtol(argv[2 + (idx + 1) % n], NULL, 10) != 0), a2);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_pre_update_backup_mode");
    }
    return 0;
}
