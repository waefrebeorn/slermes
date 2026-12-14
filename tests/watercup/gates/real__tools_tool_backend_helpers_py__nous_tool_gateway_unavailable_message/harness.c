/* gate: real__tools_tool_backend_helpers_py__nous_tool_gateway_unavailable_message
 *
 * Was a GAP SENTINEL: it returned the literal "nous_tool_gateway_unavailable_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_tools_tool_backend_helpers_nous_tool_gateway_unavailable_message (src/tools/tool_backend_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cli_tools_tool_backend_helpers_nous_tool_gateway_unavailable_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("nous_tool_gateway_unavailable_message");
        char *r = cli_tools_tool_backend_helpers_nous_tool_gateway_unavailable_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("nous_tool_gateway_unavailable_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
