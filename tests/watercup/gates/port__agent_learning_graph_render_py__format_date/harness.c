/* gate: port__agent_learning_graph_render_py__format_date — GAP sentinel for agent/learning_graph_render.py:format_date */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

/* The port exists: learning_graph_render_format_date(double) in
 * src/agent/learning_graph_render_helpers.c -- UTC "%-d %b %Y", "unknown" for
 * falsy/unrepresentable input. This gate was a GAP sentinel that echoed the name. */
char *learning_graph_render_format_date(double ts);

static void trace_one(const char *input) {
    double ts = strtod(input, NULL);
    WCUP_BEGIN("format_date");
    char *out = learning_graph_render_format_date(ts);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("format_date");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s format_date <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
