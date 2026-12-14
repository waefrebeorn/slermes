/* gate: real__agent_secret_sources_base_py__scrub_ansi
 *
 * Was a GAP SENTINEL: it returned the literal "scrub_ansi" for every input, so the gate read as a gap
 * whatever src/ held. The port is scrub_ansi (src/agent/secret_sources/secret_common.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * scrub_ansi(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("scrub_ansi");
        char *r = scrub_ansi(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("scrub_ansi");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
