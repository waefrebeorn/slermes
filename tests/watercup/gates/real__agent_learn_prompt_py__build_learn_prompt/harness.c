/* gate: real__agent_learn_prompt_py__build_learn_prompt
 *
 * Was a GAP SENTINEL: it returned the literal "build_learn_prompt" for every input, so the gate read as a gap
 * whatever src/ held. The port is alp_build_learn_prompt (src/agent/core_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * alp_build_learn_prompt(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_learn_prompt");
        char *r = alp_build_learn_prompt(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("build_learn_prompt");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
