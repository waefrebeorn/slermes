/* gate: real__agent_coding_context_py___project_facts
 *
 * Was a GAP SENTINEL: it returned the literal "_project_facts" for every input, so the gate read as a gap
 * whatever src/ held. The port is coding_context_project_facts (src/agent/coding_context.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * coding_context_project_facts(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_project_facts");
        char *r = coding_context_project_facts(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_project_facts");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
