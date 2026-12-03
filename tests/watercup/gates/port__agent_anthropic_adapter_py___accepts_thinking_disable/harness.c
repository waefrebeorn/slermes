/* gate: port__agent_anthropic_adapter_py___accepts_thinking_disable
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_accepts_thinking_disable" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/anthropic_adapter_ports.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool aa_accepts_thinking_disable(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _accepts_thinking_disable <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_accepts_thinking_disable");
        int r = (int)aa_accepts_thinking_disable(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_accepts_thinking_disable");
    }
    return 0;
}
