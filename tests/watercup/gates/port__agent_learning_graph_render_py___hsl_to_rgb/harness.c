/* gate: port__agent_learning_graph_render_py___hsl_to_rgb — GAP sentinel for agent/learning_graph_render.py:_hsl_to_rgb */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

/* The port exists: learning_graph_render_hsl_to_rgb(double, double, double) in
 * src/agent/learning_graph_render_helpers.c. This gate was still a GAP sentinel
 * ("No C port exists") echoing the function name, so it measured nothing and read
 * as a permanent mismatch.
 *
 * One scalar per case drives the HUE (the sextant branches); s and l are held at
 * values that exercise the chroma term. The twin calls the same three numbers and
 * both sides render "r,g,b". */
char *learning_graph_render_hsl_to_rgb(double h, double s, double l);

#define GATE_S 0.55
#define GATE_L 0.5

static void trace_one(const char *input) {
    double hue = strtod(input, NULL);
    WCUP_BEGIN("_hsl_to_rgb");
    char *out = learning_graph_render_hsl_to_rgb(hue, GATE_S, GATE_L);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_hsl_to_rgb");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _hsl_to_rgb <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
