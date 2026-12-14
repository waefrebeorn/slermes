/* gate: real__agent_credits_tracker_py___validate_usd
 *
 * Was a GAP SENTINEL: it returned the literal "_validate_usd" for every input, so the gate read as a gap
 * whatever src/ held. The port is crt_validate_usd (src/agent/credits_tracker_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool crt_validate_usd(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_usd");
        bool r = crt_validate_usd(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_validate_usd");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
