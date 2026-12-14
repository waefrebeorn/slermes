/* gate: real__agent_monitoring_gateway_health_export_py___metric_endpoint
 *
 * Was a GAP SENTINEL: it returned the literal "_metric_endpoint" for every input, so the gate read as a gap
 * whatever src/ held. The port is he_metric_endpoint (src/agent/monitoring/monitoring_health_export.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * he_metric_endpoint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_metric_endpoint");
        char *r = he_metric_endpoint(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_metric_endpoint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
