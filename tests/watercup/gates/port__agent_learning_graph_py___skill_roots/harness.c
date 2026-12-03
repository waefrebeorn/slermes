/* gate: port__agent_learning_graph_py___skill_roots
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_skill_roots" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_skill_roots(const char *hermes_home, const char *repo_skills_dir);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _skill_roots <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_skill_roots");
        char *r = learning_graph_skill_roots(argv[i], row1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_skill_roots");
    }
    return 0;
}
