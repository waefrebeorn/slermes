/* gate: real__agent_subdirectory_hints_py___load_hints_for_directory
 *
 * Was a GAP SENTINEL: it returned the literal "_load_hints_for_directory" for every input, so the gate read as a gap
 * whatever src/ held. The port is shi_load_hints_for_directory (src/agent/subdirectory_hints_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * shi_load_hints_for_directory(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_hints_for_directory");
        char *r = shi_load_hints_for_directory(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_load_hints_for_directory");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
