/* gate: port__tools_file_operations_py___modified_rg_capability_error
 *
 * Was a GAP SENTINEL: it returned the literal "_modified_rg_capability_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is modified_rg_capability_error (src/tools/file_operations_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * modified_rg_capability_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_modified_rg_capability_error");
        char *r = modified_rg_capability_error(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_modified_rg_capability_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
