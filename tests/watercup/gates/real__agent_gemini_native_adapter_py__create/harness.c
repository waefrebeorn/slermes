/* gate: real__agent_gemini_native_adapter_py__create
 *
 * Was a GAP SENTINEL: it returned the literal "create" for every input, so the gate read as a gap
 * whatever src/ held. The port is gna2_create (src/agent/gemini_native_helpers2.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gna2_create(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("create");
        char *r = gna2_create(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("create");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
