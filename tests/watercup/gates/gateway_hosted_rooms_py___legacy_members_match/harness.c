/* gate: gateway_hosted_rooms_py___legacy_members_match
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_legacy_members_match" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/hosted_rooms_gaps2.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool legacy_members_match(const char *existing, const char *proposed);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _legacy_members_match <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_legacy_members_match");
        int r = (int)legacy_members_match(argv[i], row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_legacy_members_match");
    }
    return 0;
}
