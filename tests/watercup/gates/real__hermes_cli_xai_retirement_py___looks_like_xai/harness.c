/* gate: real__hermes_cli_xai_retirement_py___looks_like_xai
 *
 * Was a GAP SENTINEL: it returned the literal "_looks_like_xai" for every input, so the gate read as a gap
 * whatever src/ held. The port is hermes_xai_normalize (src/hermes_cli/xai_retirement.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * hermes_xai_normalize(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_like_xai");
        const char *r = hermes_xai_normalize(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_looks_like_xai");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
