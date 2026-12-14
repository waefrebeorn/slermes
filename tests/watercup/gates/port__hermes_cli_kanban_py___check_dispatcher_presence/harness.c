/* gate: port__hermes_cli_kanban_py___check_dispatcher_presence
 *
 * Was a GAP SENTINEL: it returned the literal "_check_dispatcher_presence" for every input, so the gate read as a gap
 * whatever src/ held. The port is check_dispatcher_presence (src/hermes_cli/kanban_cmd_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool check_dispatcher_presence(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_check_dispatcher_presence");
        bool r = check_dispatcher_presence(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_check_dispatcher_presence");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
