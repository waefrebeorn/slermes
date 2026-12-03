/* gate: port__hermes_cli__early_recovery_py___pytest_owns_live_checkout
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_pytest_owns_live_checkout" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/_early_recovery.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int hermes_cli__early_recovery_u_pytest_owns_live_checkout(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _pytest_owns_live_checkout <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_pytest_owns_live_checkout");
        int r = (int)hermes_cli__early_recovery_u_pytest_owns_live_checkout(a0);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pytest_owns_live_checkout");
    }
    return 0;
}
