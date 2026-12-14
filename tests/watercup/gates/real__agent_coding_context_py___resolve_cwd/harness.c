/* gate: real__agent_coding_context_py___resolve_cwd
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_cwd" for every input, so the gate read as a gap
 * whatever src/ held. The port is coding_ctx_resolve_cwd (src/agent/coding_context.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * coding_ctx_resolve_cwd(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_cwd");
        char *r = coding_ctx_resolve_cwd(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_cwd");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
