/* gate: part__tools_write_approval_py___pending_dir
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_pending_dir" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/tools/util_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * tools_write_approval_pending_dir(const char *subsystem);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _pending_dir <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_pending_dir");
        char *r = tools_write_approval_pending_dir(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pending_dir");
    }
    return 0;
}
