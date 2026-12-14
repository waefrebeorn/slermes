/* gate: real__agent_monitoring_otlp_exporter_py___resource_attributes
 *
 * Was a GAP SENTINEL: it returned the literal "_resource_attributes" for every input, so the gate read as a gap
 * whatever src/ held. The port is otlp_exporter_resource_attributes (src/agent/monitoring/otlp_exporter.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * otlp_exporter_resource_attributes(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resource_attributes");
        char *r = otlp_exporter_resource_attributes(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resource_attributes");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
