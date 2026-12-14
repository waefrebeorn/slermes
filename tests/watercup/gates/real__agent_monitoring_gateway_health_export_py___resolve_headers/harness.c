/* gate: real__agent_monitoring_gateway_health_export_py___resolve_headers
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_headers" for every input, so the gate read as a gap
 * whatever src/ held. The port is he_resolve_headers (src/agent/monitoring/monitoring_health_export.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * he_resolve_headers(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_headers");
        char *r = he_resolve_headers(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_headers");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
