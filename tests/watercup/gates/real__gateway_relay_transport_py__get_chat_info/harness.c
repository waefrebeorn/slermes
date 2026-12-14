/* gate: real__gateway_relay_transport_py__get_chat_info
 *
 * Was a GAP SENTINEL: it returned the literal "get_chat_info" for every input, so the gate read as a gap
 * whatever src/ held. The port is rtr_get_chat_info (src/gateway/relay/relay_transport_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * rtr_get_chat_info(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_chat_info");
        char *r = rtr_get_chat_info(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_chat_info");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
