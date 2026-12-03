/* gate: port__agent_verification_stop_py___verification_snapshot
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_verification_snapshot" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/verification_stop_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * verification_stop_verification_snapshot(const char *session_id, const char *changed_paths_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _verification_snapshot <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_verification_snapshot");
        char *r = verification_stop_verification_snapshot(argv[i], row1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_verification_snapshot");
    }
    return 0;
}
