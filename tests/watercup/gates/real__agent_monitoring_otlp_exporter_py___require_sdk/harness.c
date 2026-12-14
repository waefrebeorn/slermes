/* gate: real__agent_monitoring_otlp_exporter_py___require_sdk
 *
 * Was a GAP SENTINEL: it returned the literal "_require_sdk" for every input, so the gate read as a gap
 * whatever src/ held. The port is otlp_exporter_require_sdk (src/agent/monitoring/otlp_exporter.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool otlp_exporter_require_sdk(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_require_sdk");
        bool r = otlp_exporter_require_sdk(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_require_sdk");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
