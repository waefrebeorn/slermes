/* gate: real__agent_system_prompt_py___resolve_platform_hint
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_platform_hint" for every input, so the gate read as a gap
 * whatever src/ held. The port is syp_resolve_platform_hint (src/agent/system_prompt_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * syp_resolve_platform_hint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_platform_hint");
        char *r = syp_resolve_platform_hint(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_platform_hint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
