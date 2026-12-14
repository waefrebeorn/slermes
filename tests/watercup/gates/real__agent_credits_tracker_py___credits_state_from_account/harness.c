/* gate: real__agent_credits_tracker_py___credits_state_from_account
 *
 * Was a GAP SENTINEL: it returned the literal "_credits_state_from_account" for every input, so the gate read as a gap
 * whatever src/ held. The port is crt_credits_state_from_account (src/agent/credits_tracker_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * crt_credits_state_from_account(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_credits_state_from_account");
        char *r = crt_credits_state_from_account(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_credits_state_from_account");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
