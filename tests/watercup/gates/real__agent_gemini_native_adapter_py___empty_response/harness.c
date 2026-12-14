/* gate: real__agent_gemini_native_adapter_py___empty_response
 *
 * Was a GAP SENTINEL: it returned the literal "_empty_response" for every input, so the gate read as a gap
 * whatever src/ held. The port is gna_empty_response (src/agent/gemini_native_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gna_empty_response(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_empty_response");
        char *r = gna_empty_response(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_empty_response");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
