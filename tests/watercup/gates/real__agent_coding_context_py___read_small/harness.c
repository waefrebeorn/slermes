/* gate: real__agent_coding_context_py___read_small
 *
 * Was a GAP SENTINEL: it returned the literal "_read_small" for every input, so the gate read as a gap
 * whatever src/ held. The port is coding_ctx_read_small (src/agent/coding_context.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * coding_ctx_read_small(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_small");
        char *r = coding_ctx_read_small(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_small");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
