/* gate: real__hermes_cli_commands_py___is_skill_command
 *
 * Was a GAP SENTINEL: it returned the literal "_is_skill_command" for every input, so the gate read as a gap
 * whatever src/ held. The port is cmd_is_skill_command (src/hermes_cli/commands_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool cmd_is_skill_command(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_skill_command");
        bool r = cmd_is_skill_command(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_is_skill_command");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
