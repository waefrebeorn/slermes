/* gate: port__agent_verification_stop_py___candidate_cwds
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_candidate_cwds" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/verification_stop_helpers.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int verification_stop_candidate_cwds(const char *paths_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _candidate_cwds <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_candidate_cwds");
        WCUP_VALINT(verification_stop_candidate_cwds(a0));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_candidate_cwds");
    }
    return 0;
}
