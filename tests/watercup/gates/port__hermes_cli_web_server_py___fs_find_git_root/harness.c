/* gate: port__hermes_cli_web_server_py___fs_find_git_root
 *
 * Was a GAP SENTINEL: it returned the literal "_fs_find_git_root" for every input, so the gate read as a gap
 * whatever src/ held. The port is fs_find_git_root (src/hermes_cli/web_server.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fs_find_git_root(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fs_find_git_root");
        char *r = fs_find_git_root(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_fs_find_git_root");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
