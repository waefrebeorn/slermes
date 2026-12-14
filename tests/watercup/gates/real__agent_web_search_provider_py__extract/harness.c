/* gate: real__agent_web_search_provider_py__extract
 *
 * Was a GAP SENTINEL: it returned the literal "extract" for every input, so the gate read as a gap
 * whatever src/ held. The port is wsp_extract (src/agent/web_search_provider_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * wsp_extract(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("extract");
        char *r = wsp_extract(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("extract");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
