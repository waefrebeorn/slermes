/* gate: real__agent_secret_sources_registry_py___ordered_enabled_sources
 *
 * Was a GAP SENTINEL: it returned the literal "_ordered_enabled_sources" for every input, so the gate read as a gap
 * whatever src/ held. The port is ssr_ordered_enabled_sources (src/agent/secret_sources/secret_sources_registry_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ssr_ordered_enabled_sources(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ordered_enabled_sources");
        char *r = ssr_ordered_enabled_sources(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_ordered_enabled_sources");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
