/* gate: port__hermes_cli_dump_py___get_git_commit_date
 *
 * Was a GAP SENTINEL: it returned the literal "_get_git_commit_date" for every input, so the gate read as a gap
 * whatever src/ held. The port is dmp_get_git_commit_date (src/hermes_cli/dump_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * dmp_get_git_commit_date(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_git_commit_date");
        char *r = dmp_get_git_commit_date(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_get_git_commit_date");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
