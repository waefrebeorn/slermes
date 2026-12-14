/* gate: real__agent_file_safety_py___find_sandbox_mirror_segments
 *
 * Was a GAP SENTINEL: it returned the literal "_find_sandbox_mirror_segments" for every input, so the gate read as a gap
 * whatever src/ held. The port is fsf_find_sandbox_mirror_segments (src/agent/file_safety_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fsf_find_sandbox_mirror_segments(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_find_sandbox_mirror_segments");
        char *r = fsf_find_sandbox_mirror_segments(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_find_sandbox_mirror_segments");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
