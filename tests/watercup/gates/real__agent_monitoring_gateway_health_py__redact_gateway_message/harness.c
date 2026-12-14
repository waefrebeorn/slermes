/* gate: real__agent_monitoring_gateway_health_py__redact_gateway_message
 *
 * Was a GAP SENTINEL: it returned the literal "redact_gateway_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_redact_gateway_message (src/agent/monitoring/health.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gw_redact_gateway_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("redact_gateway_message");
        char *r = gw_redact_gateway_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("redact_gateway_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
