/* gate: real__gateway_drain_control_py__clear_drain_request
 *
 * Was a GAP SENTINEL: it returned the literal "clear_drain_request" for every input, so the gate read as a gap
 * whatever src/ held. The port is gateway_drain_control_clear_drain_request (src/gateway/drain_control.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool gateway_drain_control_clear_drain_request(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("clear_drain_request");
        bool r = gateway_drain_control_clear_drain_request(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("clear_drain_request");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
