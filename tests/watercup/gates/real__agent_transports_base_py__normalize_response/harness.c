/* gate: real__agent_transports_base_py__normalize_response
 *
 * Was a GAP SENTINEL: it returned the literal "normalize_response" for every input, so the gate read as a gap
 * whatever src/ held. The port is trb_normalize_response (src/agent/transports/transports_base_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * trb_normalize_response(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_response");
        char *r = trb_normalize_response(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("normalize_response");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
