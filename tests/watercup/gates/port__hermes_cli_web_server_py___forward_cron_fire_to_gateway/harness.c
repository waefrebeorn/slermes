/* gate: port__hermes_cli_web_server_py___forward_cron_fire_to_gateway
 *
 * Was a GAP SENTINEL: it returned the literal "_forward_cron_fire_to_gateway" for every input, so the gate read as a gap
 * whatever src/ held. The port is forward_cron_fire_to_gateway (src/hermes_cli/web_server_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * forward_cron_fire_to_gateway(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_forward_cron_fire_to_gateway");
        char *r = forward_cron_fire_to_gateway(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_forward_cron_fire_to_gateway");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
