/* gate: port__agent_learning_graph_render_py__hex_to_rgb
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "hex_to_rgb" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/learning_graph_render_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * learning_graph_render_hex_to_rgb(const char *s);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hex_to_rgb <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = argv[i];
        WCUP_BEGIN("hex_to_rgb");
        char *r = learning_graph_render_hex_to_rgb(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hex_to_rgb");
    }
    return 0;
}
