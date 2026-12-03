/* gate: port__agent_auxiliary_client_py___create_with_progress_once
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_create_with_progress_once" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/auxiliary_client_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * create_with_progress_once(const char *config);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _create_with_progress_once <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_create_with_progress_once");
        char *r = create_with_progress_once(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_create_with_progress_once");
    }
    return 0;
}
