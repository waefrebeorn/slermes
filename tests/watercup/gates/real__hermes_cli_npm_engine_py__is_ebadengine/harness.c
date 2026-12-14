/* gate: real__hermes_cli_npm_engine_py__is_ebadengine
 *
 * Was a GAP SENTINEL: it returned the literal "is_ebadengine" for every input, so the gate read as a gap
 * whatever src/ held. The port is ne_is_ebadengine (src/hermes_cli/npm_engine.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool ne_is_ebadengine(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_ebadengine");
        bool r = ne_is_ebadengine(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_ebadengine");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
