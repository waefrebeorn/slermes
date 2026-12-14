/* gate: real__agent_credits_tracker_py__evaluate_credits_notices
 *
 * Was a GAP SENTINEL: it returned the literal "evaluate_credits_notices" for every input, so the gate read as a gap
 * whatever src/ held. The port is crt_evaluate_credits_notices (src/agent/credits_tracker_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * crt_evaluate_credits_notices(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("evaluate_credits_notices");
        char *r = crt_evaluate_credits_notices(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("evaluate_credits_notices");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
