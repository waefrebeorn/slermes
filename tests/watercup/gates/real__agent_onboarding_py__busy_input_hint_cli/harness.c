/* gate: real__agent_onboarding_py__busy_input_hint_cli
 *
 * Was a GAP SENTINEL: it returned the literal "busy_input_hint_cli" for every input, so the gate read as a gap
 * whatever src/ held. The port is obd_busy_input_hint_cli (src/agent/onboarding_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * obd_busy_input_hint_cli(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("busy_input_hint_cli");
        char *r = obd_busy_input_hint_cli(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("busy_input_hint_cli");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
