/* gate: real__agent_title_generator_py__derive_title
 *
 * Was a GAP SENTINEL: it returned the literal "derive_title" for every input, so the gate read as a gap
 * whatever src/ held. The port is title_derive_title (src/agent/title_generator.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * title_derive_title(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("derive_title");
        char *r = title_derive_title(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("derive_title");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
