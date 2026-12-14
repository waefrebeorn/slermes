/* gate: port__tools_schema_sanitizer_py___const_branch_type
 *
 * Was a GAP SENTINEL: it returned the literal "_const_branch_type" for every input, so the gate read as a gap
 * whatever src/ held. The port is schema_sanitizer_const_branch_type (src/tools/schema_sanitizer.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * schema_sanitizer_const_branch_type(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_const_branch_type");
        char *r = schema_sanitizer_const_branch_type(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_const_branch_type");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
