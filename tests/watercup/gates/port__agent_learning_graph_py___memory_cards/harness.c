/* gate: port__agent_learning_graph_py___memory_cards
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_memory_cards" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_memory_cards(const char *hermes_home);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _memory_cards <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_memory_cards");
        char *r = learning_graph_memory_cards(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_memory_cards");
    }
    return 0;
}
