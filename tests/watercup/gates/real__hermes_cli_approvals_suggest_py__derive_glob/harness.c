/* gate: real__hermes_cli_approvals_suggest_py__derive_glob
 *
 * Was a GAP SENTINEL: it returned the literal "derive_glob" for every input, so the gate read as a gap
 * whatever src/ held. The port is approval_derive_glob (src/tools/approval.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * approval_derive_glob(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("derive_glob");
        char *r = approval_derive_glob(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("derive_glob");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
