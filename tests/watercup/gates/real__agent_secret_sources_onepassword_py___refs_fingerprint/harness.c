/* gate: real__agent_secret_sources_onepassword_py___refs_fingerprint
 *
 * Was a GAP SENTINEL: it returned the literal "_refs_fingerprint" for every input, so the gate read as a gap
 * whatever src/ held. The port is op_refs_fingerprint (src/agent/secret_sources_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * op_refs_fingerprint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_refs_fingerprint");
        char *r = op_refs_fingerprint(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_refs_fingerprint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
