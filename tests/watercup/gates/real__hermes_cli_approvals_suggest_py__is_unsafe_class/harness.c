/* gate: real__hermes_cli_approvals_suggest_py__is_unsafe_class
 *
 * Was a GAP SENTINEL: it returned the literal "is_unsafe_class" for every input, so the gate read as a gap
 * whatever src/ held. The port is approval_is_unsafe_class (src/tools/approval.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool approval_is_unsafe_class(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_unsafe_class");
        bool r = approval_is_unsafe_class(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_unsafe_class");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
