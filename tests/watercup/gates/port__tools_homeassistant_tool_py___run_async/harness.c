/* gate: port__tools_homeassistant_tool_py___run_async
 *
 * Was a GAP SENTINEL: it returned the literal "_run_async" for every input, so the gate read as a gap
 * whatever src/ held. The port is browser_cdp_tool__run_async (src/tools/browser_cdp_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * browser_cdp_tool__run_async(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_run_async");
        char *r = browser_cdp_tool__run_async(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_run_async");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
