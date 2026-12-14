/* gate: real__agent_prompt_caching_py___build_marker
 *
 * Was a GAP SENTINEL: it returned the literal "_build_marker" for every input, so the gate read as a gap
 * whatever src/ held. The port is pca_build_marker (src/agent/prompt_caching_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * pca_build_marker(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_marker");
        char *r = pca_build_marker(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_build_marker");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
