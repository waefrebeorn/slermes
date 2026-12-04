/* gate: real__agent_insights_py___compute_tool_breakdown
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights_ports.c::ins_compute_tool_breakdown.
 *
 * Fixture: a JSON ARRAY of {"tool_name", "count"} rows. The percentage is the
 * float-faithfulness case: 1/3 of 3 calls must render "33.33333333333333", not
 * the %.17g "33.333333333333336", and a zero total must render the INT 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_compute_tool_breakdown(const char *tool_usage_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _compute_tool_breakdown <tool-usage-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_tool_breakdown");
        char *result = ins_compute_tool_breakdown(argv[i]);
        WCUP_VALSTR(result ? result : "[]");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_compute_tool_breakdown");
    }
    return 0;
}
