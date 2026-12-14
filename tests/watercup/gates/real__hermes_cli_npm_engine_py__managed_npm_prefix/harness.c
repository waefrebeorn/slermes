/* gate: real__hermes_cli_npm_engine_py__managed_npm_prefix
 *
 * Was a GAP SENTINEL: it returned the literal "managed_npm_prefix" for every input, so the gate read as a gap
 * whatever src/ held. The port is ne_managed_npm_prefix (src/hermes_cli/npm_engine.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ne_managed_npm_prefix(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("managed_npm_prefix");
        char *r = ne_managed_npm_prefix(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("managed_npm_prefix");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
