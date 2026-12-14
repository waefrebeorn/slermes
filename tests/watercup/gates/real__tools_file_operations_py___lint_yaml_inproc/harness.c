/* gate: real__tools_file_operations_py___lint_yaml_inproc
 *
 * Was a GAP SENTINEL: it returned the literal "_lint_yaml_inproc" for every input, so the gate read as a gap
 * whatever src/ held. The port is file_lint_yaml (src/tools/file_lint.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * file_lint_yaml(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_lint_yaml_inproc");
        char *r = file_lint_yaml(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_lint_yaml_inproc");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
