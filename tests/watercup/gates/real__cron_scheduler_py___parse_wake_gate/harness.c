/* gate: real__cron_scheduler_py___parse_wake_gate
 *
 * Was a GAP SENTINEL: it returned the literal "_parse_wake_gate" for every input, so the gate read as a gap
 * whatever src/ held. The port is scheduler_parse_wake_gate (src/cron/scheduler_script.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool scheduler_parse_wake_gate(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_wake_gate");
        bool r = scheduler_parse_wake_gate(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_parse_wake_gate");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
