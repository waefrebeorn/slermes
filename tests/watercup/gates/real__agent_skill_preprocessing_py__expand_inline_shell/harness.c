/* gate: real__agent_skill_preprocessing_py__expand_inline_shell
 *
 * Was a GAP SENTINEL: it returned the literal "expand_inline_shell" for every input, so the gate read as a gap
 * whatever src/ held. The port is skp_expand_inline_shell (src/agent/skill_preprocessing_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skp_expand_inline_shell(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("expand_inline_shell");
        char *r = skp_expand_inline_shell(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("expand_inline_shell");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
