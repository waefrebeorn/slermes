/* gate: real__agent_agent_init_py___custom_provider_extra_body_for_agent
 *
 * Was a GAP SENTINEL: it returned the literal "_custom_provider_extra_body_for_agent" for every input, so the gate read as a gap
 * whatever src/ held. The port is agi_custom_provider_extra_body_for_agent (src/agent/init_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * agi_custom_provider_extra_body_for_agent(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_custom_provider_extra_body_for_agent");
        char *r = agi_custom_provider_extra_body_for_agent(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_custom_provider_extra_body_for_agent");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
