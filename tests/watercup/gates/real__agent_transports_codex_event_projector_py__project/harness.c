/* gate: real__agent_transports_codex_event_projector_py__project
 *
 * Was a GAP SENTINEL: it returned the literal "project" for every input, so the gate read as a gap
 * whatever src/ held. The port is cep_project (src/agent/transports/codex_event_projector_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cep_project(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("project");
        char *r = cep_project(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("project");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
