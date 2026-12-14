/* gate: port__hermes_cli_proxy_cli_py__cmd_status
 *
 * Was a GAP SENTINEL: it returned the literal "cmd_status" for every input, so the gate read as a gap
 * whatever src/ held. The port is pxc_cmd_status (src/hermes_cli/proxy_cli_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * pxc_cmd_status(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cmd_status");
        char *r = pxc_cmd_status(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("cmd_status");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
