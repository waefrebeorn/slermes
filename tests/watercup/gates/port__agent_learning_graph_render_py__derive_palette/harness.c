/* gate: port__agent_learning_graph_render_py__derive_palette
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "derive_palette" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph_render_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_render_derive_palette(const char *primary_hex, int dark);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s derive_palette <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("derive_palette");
        char *r = learning_graph_render_derive_palette(argv[i], (int)strtol(row1, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("derive_palette");
    }
    return 0;
}
