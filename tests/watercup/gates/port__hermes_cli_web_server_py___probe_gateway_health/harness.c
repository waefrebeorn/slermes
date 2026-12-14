/* gate: port__hermes_cli_web_server_py___probe_gateway_health
 *
 * Was a GAP SENTINEL: it returned the literal "_probe_gateway_health" for every input, so the gate read as a gap
 * whatever src/ held. The port is ws_probe_gateway_health (src/hermes_cli/web_server_status.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool ws_probe_gateway_health(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_probe_gateway_health");
        bool r = ws_probe_gateway_health(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_probe_gateway_health");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
