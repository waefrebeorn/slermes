/* gate: real__agent_curator_py___strip_aux_credential
 *
 * Was a GAP SENTINEL: it returned the literal "_strip_aux_credential" for every input, so the gate read as a gap
 * whatever src/ held. The port is cur_strip_aux_credential (src/agent/curator_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cur_strip_aux_credential(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_aux_credential");
        char *r = cur_strip_aux_credential(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_strip_aux_credential");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
