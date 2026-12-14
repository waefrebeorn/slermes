/* gate: real__agent_agent_init_py___normalize_custom_provider_name
 *
 * The port already existed (agent_agent_init_u_normalize_custom_provider_name, src/agent/agent_init.c)
 * but this harness was a GAP SENTINEL that returned the literal function name for every input, so the
 * gate claimed REAL_GAP while the code was there and never measured it.
 *
 * Fixtures discriminate: outer whitespace, case folding, interior spaces -> hyphens, tabs kept,
 * empty and whitespace-only inputs.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *agent_agent_init_u_normalize_custom_provider_name(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_custom_provider_name");
        char *r = agent_agent_init_u_normalize_custom_provider_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_custom_provider_name");
    }
    return 0;
}
