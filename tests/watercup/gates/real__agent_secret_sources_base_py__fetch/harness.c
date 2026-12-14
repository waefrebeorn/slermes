/* gate: real__agent_secret_sources_base_py__fetch
 *
 * Was a GAP SENTINEL: it returned the literal "fetch" for every input, so the gate read as a gap
 * whatever src/ held. The port is ssb_fetch (src/agent/secret_sources/secret_sources_base_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ssb_fetch(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fetch");
        char *r = ssb_fetch(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("fetch");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
