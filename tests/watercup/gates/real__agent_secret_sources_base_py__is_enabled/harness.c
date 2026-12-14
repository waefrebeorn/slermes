/* gate: real__agent_secret_sources_base_py__is_enabled
 *
 * Was a GAP SENTINEL: it returned the literal "is_enabled" for every input, so the gate read as a gap
 * whatever src/ held. The port is otlp_exporter_is_enabled (src/agent/monitoring/otlp_exporter.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool otlp_exporter_is_enabled(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_enabled");
        bool r = otlp_exporter_is_enabled(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_enabled");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
