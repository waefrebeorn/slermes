/* gate: real__agent_transports_types_py__codex_reasoning_items
 *
 * Was a GAP SENTINEL: it returned the literal "codex_reasoning_items" for every input, so the gate read as a gap
 * whatever src/ held. The port is tpt_codex_reasoning_items (src/agent/transports/transports_types_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tpt_codex_reasoning_items(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("codex_reasoning_items");
        char *r = tpt_codex_reasoning_items(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("codex_reasoning_items");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
