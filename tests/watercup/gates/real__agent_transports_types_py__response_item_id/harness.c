/* gate: real__agent_transports_types_py__response_item_id
 *
 * Was a GAP SENTINEL: it returned the literal "response_item_id" for every input, so the gate read as a gap
 * whatever src/ held. The port is tpt_response_item_id (src/agent/transports/transports_types_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tpt_response_item_id(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("response_item_id");
        char *r = tpt_response_item_id(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("response_item_id");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
