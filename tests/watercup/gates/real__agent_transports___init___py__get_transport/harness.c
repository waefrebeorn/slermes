/* gate: real__agent_transports___init___py__get_transport
 *
 * Was a GAP SENTINEL: it returned the literal "get_transport" for every input, so the gate read as a gap
 * whatever src/ held. The port is tri_get_transport (src/agent/transports/transports_init_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tri_get_transport(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_transport");
        char *r = tri_get_transport(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_transport");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
