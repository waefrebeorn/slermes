/* gate: real__tools_mcp_tool_py___extract_tool_result_text
 *
 * Was a GAP SENTINEL: it returned the literal "_extract_tool_result_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcp_tool_extract_tool_result_text (src/tools/mcp_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mcp_tool_extract_tool_result_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_tool_result_text");
        char *r = mcp_tool_extract_tool_result_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_extract_tool_result_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
