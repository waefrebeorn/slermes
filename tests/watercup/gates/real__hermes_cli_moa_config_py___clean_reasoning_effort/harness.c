/* gate: real__hermes_cli_moa_config_py___clean_reasoning_effort
 *
 * Was a GAP SENTINEL: it returned the literal "_clean_reasoning_effort" for every input, so the gate read as a gap
 * whatever src/ held. The port is moa_clean_reasoning_effort (src/hermes_cli/moa_config_pure.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * moa_clean_reasoning_effort(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_clean_reasoning_effort");
        char *r = moa_clean_reasoning_effort(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_clean_reasoning_effort");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
