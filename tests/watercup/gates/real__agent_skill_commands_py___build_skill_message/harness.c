/* gate: real__agent_skill_commands_py___build_skill_message
 *
 * Was a GAP SENTINEL: it returned the literal "_build_skill_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is skc_build_skill_message (src/agent/skill_commands_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skc_build_skill_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_skill_message");
        char *r = skc_build_skill_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_build_skill_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
