/* gate: port__hermes_cli_web_server_py___gateway_ws_ticket_from_subprotocol
 *
 * Was a GAP SENTINEL: it returned the literal "_gateway_ws_ticket_from_subprotocol" for every input, so the gate read as a gap
 * whatever src/ held. The port is gateway_ws_ticket_from_subprotocol (src/hermes_cli/web_server_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gateway_ws_ticket_from_subprotocol(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_ws_ticket_from_subprotocol");
        char *r = gateway_ws_ticket_from_subprotocol(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_gateway_ws_ticket_from_subprotocol");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
