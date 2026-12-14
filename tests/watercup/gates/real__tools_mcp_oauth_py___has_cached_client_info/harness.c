/* gate: real__tools_mcp_oauth_py___has_cached_client_info
 *
 * Was a GAP SENTINEL: it returned the literal "_has_cached_client_info" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcpo_has_cached_client_info (src/tools/mcp_oauth_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool mcpo_has_cached_client_info(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_has_cached_client_info");
        bool r = mcpo_has_cached_client_info(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_has_cached_client_info");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
