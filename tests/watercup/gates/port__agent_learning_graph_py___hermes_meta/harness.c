/* gate: port__agent_learning_graph_py___hermes_meta
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_hermes_meta" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/learning_graph_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_hermes_meta(const char *fm_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _hermes_meta <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_hermes_meta");
        char *r = learning_graph_hermes_meta(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hermes_meta");
    }
    return 0;
}
