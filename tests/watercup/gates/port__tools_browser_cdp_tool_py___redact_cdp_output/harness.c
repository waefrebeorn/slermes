/* gate: port__tools_browser_cdp_tool_py___redact_cdp_output
 *
 * Was a GAP SENTINEL: it returned the literal "_redact_cdp_output" for every input, so the gate read as a gap
 * whatever src/ held. The port is browser_cdp_tool__redact_cdp_output (src/tools/browser_cdp_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * browser_cdp_tool__redact_cdp_output(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_cdp_output");
        char *r = browser_cdp_tool__redact_cdp_output(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_redact_cdp_output");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
