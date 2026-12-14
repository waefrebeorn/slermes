/* gate: real__tools_self_repo_guard_py___masked_line
 *
 * Was a GAP SENTINEL: it returned the literal "_masked_line" for every input, so the gate read as a gap
 * whatever src/ held. The port is srg_masked_line (src/tools/self_repo_guard.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * srg_masked_line(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_masked_line");
        char *r = srg_masked_line(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_masked_line");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
