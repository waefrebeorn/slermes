/* gate: real__agent_skill_commands_py__describe_skill_invocation
 *
 * Was a GAP SENTINEL: it returned the literal "describe_skill_invocation" for every input, so the gate read as a gap
 * whatever src/ held. The port is describe_skill_invocation (src/agent/skill_commands.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * describe_skill_invocation(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("describe_skill_invocation");
        char *r = describe_skill_invocation(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("describe_skill_invocation");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
