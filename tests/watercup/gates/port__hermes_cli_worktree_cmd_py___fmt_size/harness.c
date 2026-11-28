/* gate: port__hermes_cli_worktree_cmd_py___fmt_size -- port of worktree_cmd.py::_fmt_size
 *
 * Python takes ONE argument, Optional[int]:
 *     if size_mb is None: return "?"
 *     return f"{size_mb / 1024:.1f}G" if size_mb >= 1024 else f"{size_mb}M"
 *
 * The C port models that Optional as (has_size, size_mb), which is fine -- but the previous harness fed
 * the FIXTURE into has_size and a neighbouring fixture into size_mb, so `size_mb` was never the value
 * under test and every cup diverged (its answers were Python's answers for the NEXT fixture, which is
 * the tell). The fixture now drives size_mb, and the literal "None" (what the runner writes for a null
 * input) drives the absent branch.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern char * worktree_cmd_fmt_size(int has_size, int size_mb);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s worktree_cmd_fmt_size <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("worktree_cmd_fmt_size");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    int has_size = (strcmp(argv[i], "None") != 0);
    char * result = worktree_cmd_fmt_size(has_size, has_size ? (int)strtol(argv[i], NULL, 10) : 0);
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("worktree_cmd_fmt_size");
    }
    return 0;
}
