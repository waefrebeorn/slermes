/* gate: port__gateway_run_py___deep_merge_request_overrides
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_deep_merge_request_overrides" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/run_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * deep_merge_request_overrides(const char *base, const char *override);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _deep_merge_request_overrides <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_deep_merge_request_overrides");
        char *r = deep_merge_request_overrides(argv[i], row1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_deep_merge_request_overrides");
    }
    return 0;
}
