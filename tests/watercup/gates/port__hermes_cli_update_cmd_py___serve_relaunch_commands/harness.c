/* gate: port__hermes_cli_update_cmd_py___serve_relaunch_commands
 *
 * Was a GAP SENTINEL: it returned the literal "_serve_relaunch_commands" for every input, so the gate read as a gap
 * whatever src/ held. The port is serve_relaunch_commands (src/hermes_cli/update_cmd_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * serve_relaunch_commands(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_serve_relaunch_commands");
        char *r = serve_relaunch_commands(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_serve_relaunch_commands");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
