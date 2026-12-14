/* gate: real__agent_verify_hooks_py___agent_cfg
 *
 * Was a GAP SENTINEL: it returned the literal "_agent_cfg" for every input, so the gate read as a gap
 * whatever src/ held. The port is agent_verify_hooks__agent_cfg (src/agent/verify_hooks.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * agent_verify_hooks__agent_cfg(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_agent_cfg");
        char *r = agent_verify_hooks__agent_cfg(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_agent_cfg");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
