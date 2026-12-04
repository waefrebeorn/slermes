/* gate: real__agent_insights_py___compute_activity_patterns
 *
 * WIRED TO THE PORT (was a gap sentinel that returned the function's name).
 * Port: src/agent/insights_ports.c::ins_compute_activity_patterns.
 *
 * Fixture: a JSON ARRAY of session rows carrying `started_at` epoch seconds.
 * The counts are LOCAL-time derived on both sides (datetime.fromtimestamp vs
 * localtime), so the fixture pins times inside one day rather than near
 * midnight where a TZ mismatch would look like a port bug.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_compute_activity_patterns(const char *sessions_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _compute_activity_patterns <sessions-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_activity_patterns");
        char *result = ins_compute_activity_patterns(argv[i]);
        WCUP_VALSTR(result ? result : "{}");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_compute_activity_patterns");
    }
    return 0;
}
