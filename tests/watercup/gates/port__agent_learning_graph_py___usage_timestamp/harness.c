/* gate: port__agent_learning_graph_py___usage_timestamp
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "learning_graph_usage_timestamp" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/learning_graph_helpers.c, long long)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern long long learning_graph_usage_timestamp(const char *rec_json, int *found);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s learning_graph_usage_timestamp <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("learning_graph_usage_timestamp");
        WCUP_VALINT(learning_graph_usage_timestamp(argv[i], (int *)strtol(row1, NULL, 10)));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("learning_graph_usage_timestamp");
    }
    return 0;
}
