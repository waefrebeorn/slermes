/* gate: real__agent_transports_base_py__convert_tools
 *
 * Was a GAP SENTINEL: it returned the literal "convert_tools" for every input, so the gate read as a gap
 * whatever src/ held. The port is trb_convert_tools (src/agent/transports/transports_base_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * trb_convert_tools(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("convert_tools");
        char *r = trb_convert_tools(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("convert_tools");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
