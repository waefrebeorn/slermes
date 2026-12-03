/* gate: port__agent_learning_graph_py__build_learning_graph
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "build_learning_graph" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_build(const char *hermes_home, const char *repo_skills_dir);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s build_learning_graph <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("build_learning_graph");
        char *r = learning_graph_build(argv[i], row1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_learning_graph");
    }
    return 0;
}
