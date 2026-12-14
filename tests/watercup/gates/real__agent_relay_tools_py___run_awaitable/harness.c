/* gate: real__agent_relay_tools_py___run_awaitable
 *
 * Was a GAP SENTINEL: it returned the literal "_run_awaitable" for every input, so the gate read as a gap
 * whatever src/ held. The port is relay_tools_run_awaitable (src/agent/relay_tools.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * relay_tools_run_awaitable(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_run_awaitable");
        char *r = relay_tools_run_awaitable(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_run_awaitable");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
