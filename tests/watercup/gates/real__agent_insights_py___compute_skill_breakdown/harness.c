/* gate: real__agent_insights_py___compute_skill_breakdown
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights_ports.c::ins_compute_skill_breakdown.
 *
 * Fixture: a JSON ARRAY of skill rows. Covers the reversed tuple sort
 * (total, view, manage, last_used_at or 0, skill) -- including a full tie that
 * only the descending skill NAME can break -- plus a None last_used_at and a
 * zero action total where Python emits the INT 0 percentage.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_compute_skill_breakdown(const char *skill_usage_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _compute_skill_breakdown <skill-usage-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_skill_breakdown");
        char *result = ins_compute_skill_breakdown(argv[i]);
        WCUP_VALSTR(result ? result : "{}");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_compute_skill_breakdown");
    }
    return 0;
}
