/* gate: real__tools_mcp_tool_py___unwrap_exception_group
 *
 * Was a GAP SENTINEL: it returned the literal "_unwrap_exception_group" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcp_unwrap_exception_group (src/tools/mcp_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * mcp_unwrap_exception_group(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_unwrap_exception_group");
        const char *r = mcp_unwrap_exception_group(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_unwrap_exception_group");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
