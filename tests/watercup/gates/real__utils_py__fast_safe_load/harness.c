/* gate: real__utils_py__fast_safe_load
 *
 * Was a GAP SENTINEL: it returned the literal "fast_safe_load" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_fast_safe_load (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * util_fast_safe_load(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fast_safe_load");
        char *r = util_fast_safe_load(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("fast_safe_load");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
