/* gate: port__gateway_authz_mixin_py___authorization_adapter
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "authz_authorization_adapter" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/authz_mixin.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int authz_authorization_adapter(const char *platform,
                                                        const char *profile);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s authz_authorization_adapter <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("authz_authorization_adapter");
        WCUP_VALINT(authz_authorization_adapter(a0, a1));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("authz_authorization_adapter");
    }
    return 0;
}
