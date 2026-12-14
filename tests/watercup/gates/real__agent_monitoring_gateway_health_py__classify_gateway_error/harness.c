/* gate: real__agent_monitoring_gateway_health_py__classify_gateway_error
 *
 * Was a GAP SENTINEL: it returned the literal "classify_gateway_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_classify_gateway_error (src/agent/monitoring/health.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * gw_classify_gateway_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("classify_gateway_error");
        const char *r = gw_classify_gateway_error(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("classify_gateway_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
