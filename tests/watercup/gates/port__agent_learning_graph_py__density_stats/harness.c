/* gate: port__agent_learning_graph_py__density_stats
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "density_stats" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\learning_graph_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_density_stats(const char *nodes_json, const char *edges_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s density_stats <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("density_stats");
        char *r = learning_graph_density_stats(a0, a1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("density_stats");
    }
    return 0;
}
