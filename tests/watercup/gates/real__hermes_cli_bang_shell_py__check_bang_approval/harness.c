/* gate: real__hermes_cli_bang_shell_py__check_bang_approval
 *
 * Was a GAP SENTINEL: it returned the literal "check_bang_approval" for every input, so the gate read as a gap
 * whatever src/ held. The port is bang_shell_check_approval (src/hermes_cli/bang_shell.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bang_shell_check_approval(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("check_bang_approval");
        char *r = bang_shell_check_approval(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("check_bang_approval");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
