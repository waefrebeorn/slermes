/* gate: part__hermes_cli_main_py___is_termux_fast_version_argv
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_is_termux_fast_version_argv" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/main_wrappers.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int main_u_is_termux_fast_version_argv(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _is_termux_fast_version_argv <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_is_termux_fast_version_argv");
        WCUP_VALINT(main_u_is_termux_fast_version_argv(argv[i]));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_termux_fast_version_argv");
    }
    return 0;
}
