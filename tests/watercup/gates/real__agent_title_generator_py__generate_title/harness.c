/* gate: real__agent_title_generator_py__generate_title
 *
 * Was a GAP SENTINEL: it returned the literal "generate_title" for every input, so the gate read as a gap
 * whatever src/ held. The port is tig_generate_title (src/agent/title_generator_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tig_generate_title(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("generate_title");
        char *r = tig_generate_title(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("generate_title");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
