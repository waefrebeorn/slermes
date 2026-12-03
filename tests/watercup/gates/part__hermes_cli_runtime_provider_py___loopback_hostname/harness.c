/* gate: part__hermes_cli_runtime_provider_py___loopback_hostname
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_loopback_hostname" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/provider_registry.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool provider_loopback_hostname(const char *host);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _loopback_hostname <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_loopback_hostname");
        int r = (int)provider_loopback_hostname(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_loopback_hostname");
    }
    return 0;
}
