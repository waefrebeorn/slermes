/* gate: real__hermes_cli_npm_engine_py__required_npm_range
 *
 * Was a GAP SENTINEL: it returned the literal "required_npm_range" for every input, so the gate read as a gap
 * whatever src/ held. The port is ne_required_npm_range (src/hermes_cli/npm_engine.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ne_required_npm_range(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("required_npm_range");
        char *r = ne_required_npm_range(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("required_npm_range");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
