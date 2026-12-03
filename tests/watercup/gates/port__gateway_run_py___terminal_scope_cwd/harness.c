/* gate: port__gateway_run_py___terminal_scope_cwd
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_terminal_scope_cwd" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/run_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * terminal_scope_cwd(const char *default_val);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _terminal_scope_cwd <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_terminal_scope_cwd");
        char *r = terminal_scope_cwd(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_terminal_scope_cwd");
    }
    return 0;
}
