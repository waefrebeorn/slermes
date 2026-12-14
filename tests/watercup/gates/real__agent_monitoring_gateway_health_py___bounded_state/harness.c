/* gate: real__agent_monitoring_gateway_health_py___bounded_state
 *
 * Was a GAP SENTINEL: it returned the literal "_bounded_state" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_bounded_state (src/agent/monitoring/health.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * gw_bounded_state(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_bounded_state");
        const char *r = gw_bounded_state(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_bounded_state");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
