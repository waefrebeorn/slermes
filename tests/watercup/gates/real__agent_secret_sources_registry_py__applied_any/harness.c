/* gate: real__agent_secret_sources_registry_py__applied_any
 *
 * Was a GAP SENTINEL: it returned the literal "applied_any" for every input, so the gate read as a gap
 * whatever src/ held. The port is ssr_applied_any (src/agent/secret_sources/secret_sources_registry_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool ssr_applied_any(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("applied_any");
        bool r = ssr_applied_any(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("applied_any");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
