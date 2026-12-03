/* gate: port__agent_learning_graph_render_py___period_key
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_period_key" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph_render_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_render_period_key(double ts, const char *granularity);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _period_key <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("_period_key");
        char *r = learning_graph_render_period_key(strtod(argv[i], NULL), a1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_period_key");
    }
    return 0;
}
