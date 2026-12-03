/* gate: port__hermes_cli_approvals_test_py___render_text
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_render_text" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/approvals_suggest.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * approvals_test_render_text(const char *verdict_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _render_text <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_render_text");
        char *r = approvals_test_render_text(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_render_text");
    }
    return 0;
}
