/* gate: real__agent_system_prompt_py__build_system_prompt_parts
 *
 * Was a GAP SENTINEL: it returned the literal "build_system_prompt_parts" for every input, so the gate read as a gap
 * whatever src/ held. The port is syp_build_system_prompt_parts (src/agent/system_prompt_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * syp_build_system_prompt_parts(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_system_prompt_parts");
        char *r = syp_build_system_prompt_parts(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("build_system_prompt_parts");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
