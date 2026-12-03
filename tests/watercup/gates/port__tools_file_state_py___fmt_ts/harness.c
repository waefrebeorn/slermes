/* gate: port__tools_file_state_py___fmt_ts
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_fmt_ts" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/tools/file_state_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * file_state_fmt_ts(double ts);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _fmt_ts <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_fmt_ts");
        char *r = file_state_fmt_ts(strtod(argv[i], NULL));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fmt_ts");
    }
    return 0;
}
