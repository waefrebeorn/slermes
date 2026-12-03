/* gate: port__hermes_cli_main_py___infer_stepfun_region
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_infer_stepfun_region" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\main_helpers.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * infer_stepfun_region(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _infer_stepfun_region <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_infer_stepfun_region");
        char *r = infer_stepfun_region(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_infer_stepfun_region");
    }
    return 0;
}
