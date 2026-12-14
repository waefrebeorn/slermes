/* gate: real__hermes_cli_bang_shell_py__resolve_bang_cwd
 *
 * Was a GAP SENTINEL: it returned the literal "resolve_bang_cwd" for every input, so the gate read as a gap
 * whatever src/ held. The port is bang_shell_resolve_cwd (src/hermes_cli/bang_shell.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * bang_shell_resolve_cwd(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_bang_cwd");
        const char *r = bang_shell_resolve_cwd(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("resolve_bang_cwd");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
