/* gate: real__agent_credential_sources_py___clear_auth_store_provider
 *
 * Was a GAP SENTINEL: it returned the literal "_clear_auth_store_provider" for every input, so the gate read as a gap
 * whatever src/ held. The port is crs_clear_auth_store_provider (src/agent/credential_sources_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool crs_clear_auth_store_provider(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_clear_auth_store_provider");
        bool r = crs_clear_auth_store_provider(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_clear_auth_store_provider");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
