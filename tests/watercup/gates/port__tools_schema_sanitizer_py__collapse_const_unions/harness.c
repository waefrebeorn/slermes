/* gate: port__tools_schema_sanitizer_py__collapse_const_unions
 *
 * Was a GAP SENTINEL: it returned the literal "collapse_const_unions" for every input, so the gate read as a gap
 * whatever src/ held. The port is schema_sanitizer_collapse_const_unions (src/tools/schema_sanitizer.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * schema_sanitizer_collapse_const_unions(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("collapse_const_unions");
        char *r = schema_sanitizer_collapse_const_unions(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("collapse_const_unions");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
