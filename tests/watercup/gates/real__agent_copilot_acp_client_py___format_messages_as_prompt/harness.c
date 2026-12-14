/* gate: real__agent_copilot_acp_client_py___format_messages_as_prompt
 *
 * Was a GAP SENTINEL: it returned the literal "_format_messages_as_prompt" for every input, so the gate read as a gap
 * whatever src/ held. The port is cac_format_messages_as_prompt (src/agent/copilot_acp_client_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cac_format_messages_as_prompt(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_messages_as_prompt");
        char *r = cac_format_messages_as_prompt(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_format_messages_as_prompt");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
