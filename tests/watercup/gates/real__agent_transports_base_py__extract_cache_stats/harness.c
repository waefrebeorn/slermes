/* gate: real__agent_transports_base_py__extract_cache_stats
 *
 * Was a GAP SENTINEL: it returned the literal "extract_cache_stats" for every input, so the gate read as a gap
 * whatever src/ held. The port is trb_extract_cache_stats (src/agent/transports/transports_base_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * trb_extract_cache_stats(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("extract_cache_stats");
        char *r = trb_extract_cache_stats(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("extract_cache_stats");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
