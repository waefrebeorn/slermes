/* gate: real__tools_mcp_oauth_py___cimd_rejected_path
 *
 * Was a GAP SENTINEL: it returned the literal "_cimd_rejected_path" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcpo_cimd_rejected_path (src/tools/mcp_oauth_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mcpo_cimd_rejected_path(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cimd_rejected_path");
        char *r = mcpo_cimd_rejected_path(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_cimd_rejected_path");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
