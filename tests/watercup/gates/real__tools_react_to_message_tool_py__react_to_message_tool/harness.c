/* gate: real__tools_react_to_message_tool_py__react_to_message_tool
 *
 * Was a GAP SENTINEL: it returned the literal "react_to_message_tool" for every input, so the gate read as a gap
 * whatever src/ held. The port is react_to_message_tool (src/hermes_cli/util_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * react_to_message_tool(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("react_to_message_tool");
        char *r = react_to_message_tool(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("react_to_message_tool");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
