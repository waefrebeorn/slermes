/* gate: port__gateway_authz_mixin_py___platform_gate_env
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_platform_gate_env" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/authz_mixin.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int gateway_authz_mixin_u_platform_gate_env(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _platform_gate_env <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_platform_gate_env");
        WCUP_VALINT(gateway_authz_mixin_u_platform_gate_env(argv[i]));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_platform_gate_env");
    }
    return 0;
}
