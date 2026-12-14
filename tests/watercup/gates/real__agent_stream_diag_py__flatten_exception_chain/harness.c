/* gate: real__agent_stream_diag_py__flatten_exception_chain
 *
 * Was a GAP SENTINEL: it returned the literal "flatten_exception_chain" for every input, so the gate read as a gap
 * whatever src/ held. The port is sdi_flatten_exception_chain (src/agent/stream_diag_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * sdi_flatten_exception_chain(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("flatten_exception_chain");
        char *r = sdi_flatten_exception_chain(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("flatten_exception_chain");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
