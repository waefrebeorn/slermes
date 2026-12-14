/* gate: real__hermes_cli_commands_py___build_description
 *
 * Was a GAP SENTINEL: it returned the literal "_build_description" for every input, so the gate read as a gap
 * whatever src/ held. The port is cmd_build_description (src/hermes_cli/commands_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * cmd_build_description(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_description");
        const char *r = cmd_build_description(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_build_description");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
