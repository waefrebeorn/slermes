/* gate: real__agent_monitoring_gateway_health_py__source_logger_for_export
 *
 * Was a GAP SENTINEL: it returned the literal "source_logger_for_export" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_source_logger_for_export (src/agent/monitoring/health.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * gw_source_logger_for_export(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("source_logger_for_export");
        const char *r = gw_source_logger_for_export(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("source_logger_for_export");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
