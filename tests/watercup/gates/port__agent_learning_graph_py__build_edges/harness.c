/* gate: port__agent_learning_graph_py__build_edges
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "build_edges" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\learning_graph_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_build_edges(const char *nodes_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s build_edges <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("build_edges");
        char *r = learning_graph_build_edges(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_edges");
    }
    return 0;
}
