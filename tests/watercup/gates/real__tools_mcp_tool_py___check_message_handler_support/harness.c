/* gate: real__tools_mcp_tool_py___check_message_handler_support
 *
 * Was a GAP SENTINEL: it returned the literal "_check_message_handler_support" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcp_tool_check_message_handler_support (src/tools/mcp_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool mcp_tool_check_message_handler_support(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_check_message_handler_support");
        bool r = mcp_tool_check_message_handler_support(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_check_message_handler_support");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
