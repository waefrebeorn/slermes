/* gate: real__agent_backend_identity_py___norm_provider
 *
 * Was a GAP SENTINEL: it returned the literal "_norm_provider" for every input, so the gate read as a gap
 * whatever src/ held. The port is agent_backend_identity_norm_provider (src/agent/backend_identity.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * agent_backend_identity_norm_provider(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_norm_provider");
        char *r = agent_backend_identity_norm_provider(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_norm_provider");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
