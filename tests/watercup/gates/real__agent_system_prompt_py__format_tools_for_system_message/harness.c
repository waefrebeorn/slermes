/* gate: real__agent_system_prompt_py__format_tools_for_system_message
 *
 * Was a GAP SENTINEL: it returned the literal "format_tools_for_system_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is syp_format_tools_for_system_message (src/agent/system_prompt_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * syp_format_tools_for_system_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_tools_for_system_message");
        char *r = syp_format_tools_for_system_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("format_tools_for_system_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
