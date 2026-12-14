/* gate: real__hermes_cli_approvals_suggest_py__normalize_command
 *
 * Was a GAP SENTINEL: it returned the literal "normalize_command" for every input, so the gate read as a gap
 * whatever src/ held. The port is approval_normalize_command (src/tools/approval.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * approval_normalize_command(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_command");
        char *r = approval_normalize_command(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("normalize_command");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
