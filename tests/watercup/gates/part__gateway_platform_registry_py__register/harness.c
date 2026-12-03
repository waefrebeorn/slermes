/* gate: part__gateway_platform_registry_py__register
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "register" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platform_registry_ports.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int prg_register(const char *name, const char *entry_desc);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s register <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("register");
        WCUP_VALINT(prg_register(argv[i], row1));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("register");
    }
    return 0;
}
