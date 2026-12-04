/* gate: real__agent_insights_py__format_gateway
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights_ports.c::ins_format_gateway.
 *
 * Fixture: one full report dict per case. Covers the blank-line layout of the
 * "\n".join(lines) assembly, "{:,}" grouping, the cost bucket filter (a
 * sub-cent estimate renders 4dp; zero buckets are dropped, and the whole cost
 * line disappears when all three are empty), the first-5/first-8 cuts, the
 * platforms>1 rule, the ", last used %b %d" suffix and the busiest 12-hour clock.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_format_gateway(const char *report_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness format_gateway <report-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_gateway");
        char *result = ins_format_gateway(argv[i]);
        WCUP_VALSTR(result ? result : "");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("format_gateway");
    }
    return 0;
}
