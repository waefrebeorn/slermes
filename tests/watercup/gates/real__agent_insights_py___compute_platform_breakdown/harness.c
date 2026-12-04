/* gate: real__agent_insights_py___compute_platform_breakdown
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the
 * literal string "_compute_platform_breakdown" without calling anything, so the
 * gate reported REAL_GAP whatever the port did. The port exists
 * (src/agent/insights_ports.c::ins_compute_platform_breakdown) and is called
 * below.
 *
 * Fixture: a JSON ARRAY of session rows, one case per argv item. The port
 * returns compact JSON; the twin dumps the live method's list of dicts with the
 * same compact separators, so the cup compares bytes, not string formatting.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *ins_compute_platform_breakdown(const char *sessions_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _compute_platform_breakdown <sessions-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_platform_breakdown");
        char *result = ins_compute_platform_breakdown(argv[i]);
        WCUP_VALSTR(result ? result : "[]");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_compute_platform_breakdown");
    }
    return 0;
}
