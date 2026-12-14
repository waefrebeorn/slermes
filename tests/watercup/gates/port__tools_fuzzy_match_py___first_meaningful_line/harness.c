/* gate: port__tools_fuzzy_match_py___first_meaningful_line
 *
 * Was a GAP SENTINEL: it returned the literal "_first_meaningful_line" for every input, so the gate read as a gap
 * whatever src/ held. The port is fuzzy_match_first_meaningful_line (src/tools/fuzzy_match_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fuzzy_match_first_meaningful_line(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_first_meaningful_line");
        char *r = fuzzy_match_first_meaningful_line(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_first_meaningful_line");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
