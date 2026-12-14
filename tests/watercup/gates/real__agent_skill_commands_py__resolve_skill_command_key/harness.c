/* gate: real__agent_skill_commands_py__resolve_skill_command_key
 *
 * Was a GAP SENTINEL: it returned the literal "resolve_skill_command_key" for every input, so the gate read as a gap
 * whatever src/ held. The port is skc_resolve_skill_command_key (src/agent/skill_commands_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skc_resolve_skill_command_key(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_skill_command_key");
        char *r = skc_resolve_skill_command_key(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("resolve_skill_command_key");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
