/* gate: real__agent_trajectory_py__convert_scratchpad_to_think
 *
 * Was a GAP SENTINEL: it returned the literal "convert_scratchpad_to_think" for every input, so the gate read as a gap
 * whatever src/ held. The port is trj_convert_scratchpad_to_think (src/agent/trajectory_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * trj_convert_scratchpad_to_think(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("convert_scratchpad_to_think");
        char *r = trj_convert_scratchpad_to_think(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("convert_scratchpad_to_think");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
