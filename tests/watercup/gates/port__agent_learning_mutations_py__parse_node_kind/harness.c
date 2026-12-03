/* gate: port__agent_learning_mutations_py__parse_node_kind
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "parse_node_kind" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_mutations.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_mutations_parse_node_kind(const char *node_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s parse_node_kind <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("parse_node_kind");
        char *r = learning_mutations_parse_node_kind(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("parse_node_kind");
    }
    return 0;
}
