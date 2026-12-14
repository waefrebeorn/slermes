/* gate: port__agent_learning_graph_py___memory_cards
 *
 * Was a GAP SENTINEL: it returned the literal "_memory_cards" for every input, so the gate read as a gap
 * whatever src/ held. The port is learning_graph_memory_cards (src/agent/learning_graph.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * learning_graph_memory_cards(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_memory_cards");
        char *r = learning_graph_memory_cards(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_memory_cards");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
