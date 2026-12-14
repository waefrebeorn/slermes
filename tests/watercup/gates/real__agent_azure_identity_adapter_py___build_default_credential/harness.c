/* gate: real__agent_azure_identity_adapter_py___build_default_credential
 *
 * Was a GAP SENTINEL: it returned the literal "_build_default_credential" for every input, so the gate read as a gap
 * whatever src/ held. The port is azu_build_default_credential (src/agent/azure_identity_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * azu_build_default_credential(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_default_credential");
        char *r = azu_build_default_credential(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_build_default_credential");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
