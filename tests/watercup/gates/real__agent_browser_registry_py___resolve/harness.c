/* gate: real__agent_browser_registry_py___resolve
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve" for every input, so the gate read as a gap
 * whatever src/ held. The port is bsr_resolve (src/agent/browser_registry_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bsr_resolve(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve");
        char *r = bsr_resolve(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
