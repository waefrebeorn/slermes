/* gate: real__agent_agent_init_py___merge_custom_provider_extra_body
 *
 * Was a GAP SENTINEL: it returned the literal "_merge_custom_provider_extra_body" for every input, so the gate read as a gap
 * whatever src/ held. The port is agi_merge_custom_provider_extra_body (src/agent/init_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * agi_merge_custom_provider_extra_body(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_merge_custom_provider_extra_body");
        char *r = agi_merge_custom_provider_extra_body(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_merge_custom_provider_extra_body");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
