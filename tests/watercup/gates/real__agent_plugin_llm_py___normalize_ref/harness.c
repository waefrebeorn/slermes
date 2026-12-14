/* gate: real__agent_plugin_llm_py___normalize_ref
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_ref" for every input, so the gate read as a gap
 * whatever src/ held. The port is pll_normalize_ref (src/agent/plugin_llm.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * pll_normalize_ref(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_ref");
        char *r = pll_normalize_ref(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_ref");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
