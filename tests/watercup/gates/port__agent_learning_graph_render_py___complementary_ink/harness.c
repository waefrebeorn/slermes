/* gate: port__agent_learning_graph_render_py___complementary_ink
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_complementary_ink" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph_render_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_render_complementary_ink(int r, int g, int b);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _complementary_ink <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        WCUP_BEGIN("_complementary_ink");
        char *r = learning_graph_render_complementary_ink((int)strtol(argv[i], NULL, 10), (int)strtol(row1, NULL, 10), (int)strtol(row2, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_complementary_ink");
    }
    return 0;
}
