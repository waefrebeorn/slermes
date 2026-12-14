/* gate: real__agent_verify_hooks_py__coding_verify_guidance
 *
 * Was a GAP SENTINEL: it returned the literal "coding_verify_guidance" for every input, so the gate read as a gap
 * whatever src/ held. The port is agent_verify_hooks_coding_verify_guidance (src/agent/verify_hooks.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * agent_verify_hooks_coding_verify_guidance(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("coding_verify_guidance");
        const char *r = agent_verify_hooks_coding_verify_guidance(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("coding_verify_guidance");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
