/* gate: real__agent_title_generator_py___extract_title_text
 *
 * Was a GAP SENTINEL: it returned the literal "_extract_title_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is title_extract_title_text (src/agent/title_generator.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * title_extract_title_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_title_text");
        char *r = title_extract_title_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_extract_title_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
