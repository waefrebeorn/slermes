/* gate: port__hermes_cli_update_cmd_py___format_time_ago
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_format_time_ago" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\update_cmd.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * uc_format_time_ago(const char *iso_ts);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _format_time_ago <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_format_time_ago");
        char *r = uc_format_time_ago(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_time_ago");
    }
    return 0;
}
