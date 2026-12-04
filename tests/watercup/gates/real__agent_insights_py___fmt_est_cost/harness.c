/* gate: real__agent_insights_py___fmt_est_cost
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights.c::insights_fmt_est_cost ->
 *       src/agent/usage_pricing.c::usage_pricing_format_cost_label.
 *
 * The fixtures are the reason this gate exists: 0.0 renders "$0.00" (not
 * "~$0.00"), a sub-cent amount keeps 4 decimals so it never collapses to a
 * zero-looking label (#79220), a NEGATIVE amount also takes the < 0.01 branch
 * and so renders with 4 decimals, and large amounts take 2.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern void insights_fmt_est_cost(double est_cost, char *buf, size_t bufsz);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _fmt_est_cost <amount>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fmt_est_cost");
        char buf[128] = {0};
        insights_fmt_est_cost(strtod(argv[i], NULL), buf, sizeof buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_fmt_est_cost");
    }
    return 0;
}
