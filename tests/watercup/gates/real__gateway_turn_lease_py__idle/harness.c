/* gate: real__gateway_turn_lease_py__idle
 *
 * Was a GAP SENTINEL: it returned the literal "idle" for every input, so the gate read as a gap
 * whatever src/ held. The port is tls_idle (src/gateway/turn_lease_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool tls_idle(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("idle");
        bool r = tls_idle(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("idle");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
