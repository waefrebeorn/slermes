/* gate: real__agent_context_references_py___code_fence_language
 *
 * Was a GAP SENTINEL: it returned the literal "_code_fence_language" for every input, so the gate read as a gap
 * whatever src/ held. The port is crf_code_fence_language (src/agent/context_references_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * crf_code_fence_language(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_code_fence_language");
        char *r = crf_code_fence_language(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_code_fence_language");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
