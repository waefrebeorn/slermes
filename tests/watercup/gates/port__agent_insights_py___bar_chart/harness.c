/* gate: port__agent_insights_py___bar_chart
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "ins_bar_chart" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/insights_ports.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * ins_bar_chart(const long *values, long count, long max_bar);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s ins_bar_chart <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        WCUP_BEGIN("ins_bar_chart");
        char *r = ins_bar_chart((const long *)strtol(argv[i], NULL, 10), (long)strtol(row1, NULL, 10), (long)strtol(row2, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("ins_bar_chart");
    }
    return 0;
}
