/* gate: real__agent_transports_codex_event_projector_py___project_dynamic_tool_call
 *
 * Was a GAP SENTINEL: it returned the literal "_project_dynamic_tool_call" for every input, so the gate read as a gap
 * whatever src/ held. The port is cep_project_dynamic_tool_call (src/agent/transports/codex_event_projector_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cep_project_dynamic_tool_call(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_project_dynamic_tool_call");
        char *r = cep_project_dynamic_tool_call(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_project_dynamic_tool_call");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
