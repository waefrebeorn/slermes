/* gate: real__agent_insights_py___compute_top_sessions
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights_ports.c::ins_compute_top_sessions.
 *
 * Fixture: a JSON ARRAY of session rows. Covers the four labels, the
 * "first maximum wins" rule for every metric, the "{:,}" token grouping, the
 * duration ladder (s/m/h+min/d) and the "%b %d" date label.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_compute_top_sessions(const char *sessions_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _compute_top_sessions <sessions-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_top_sessions");
        char *result = ins_compute_top_sessions(argv[i]);
        WCUP_VALSTR(result ? result : "[]");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_compute_top_sessions");
    }
    return 0;
}
