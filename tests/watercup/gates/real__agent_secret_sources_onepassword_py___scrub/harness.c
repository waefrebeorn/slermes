/* gate: real__agent_secret_sources_onepassword_py___scrub
 *
 * Was a GAP SENTINEL: it returned the literal "_scrub" for every input, so the gate read as a gap
 * whatever src/ held. The port is op_scrub (src/agent/secret_sources_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * op_scrub(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_scrub");
        char *r = op_scrub(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_scrub");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
