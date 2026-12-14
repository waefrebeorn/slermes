/* gate: real__tools_mcp_tool_py___context_var_value
 *
 * Was a GAP SENTINEL: it returned the literal "_context_var_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcp_context_var_value (src/tools/mcp_tool_pure.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mcp_context_var_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_context_var_value");
        char *r = mcp_context_var_value(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_context_var_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
