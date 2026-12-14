/* gate: real__agent_transports_base_py__validate_response
 *
 * Was a GAP SENTINEL: it returned the literal "validate_response" for every input, so the gate read as a gap
 * whatever src/ held. The port is trb_validate_response (src/agent/transports/transports_base_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool trb_validate_response(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("validate_response");
        bool r = trb_validate_response(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("validate_response");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
