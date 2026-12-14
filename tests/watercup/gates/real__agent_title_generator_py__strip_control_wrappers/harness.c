/* gate: real__agent_title_generator_py__strip_control_wrappers
 *
 * Was a GAP SENTINEL: it returned the literal "strip_control_wrappers" for every input, so the gate read as a gap
 * whatever src/ held. The port is title_strip_control_wrappers (src/agent/title_generator.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * title_strip_control_wrappers(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("strip_control_wrappers");
        char *r = title_strip_control_wrappers(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("strip_control_wrappers");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
