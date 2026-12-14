/* gate: real__agent_secret_sources__cache_py__resolve_cache_home
 *
 * Was a GAP SENTINEL: it returned the literal "resolve_cache_home" for every input, so the gate read as a gap
 * whatever src/ held. The port is scc_resolve_cache_home (src/agent/secret_sources/secret_sources_cache_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * scc_resolve_cache_home(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_cache_home");
        char *r = scc_resolve_cache_home(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("resolve_cache_home");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
