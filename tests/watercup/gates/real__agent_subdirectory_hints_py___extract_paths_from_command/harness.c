/* gate: real__agent_subdirectory_hints_py___extract_paths_from_command
 *
 * Was a GAP SENTINEL: it returned the literal "_extract_paths_from_command" for every input, so the gate read as a gap
 * whatever src/ held. The port is shi_extract_paths_from_command (src/agent/subdirectory_hints_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * shi_extract_paths_from_command(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_paths_from_command");
        char *r = shi_extract_paths_from_command(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_extract_paths_from_command");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
