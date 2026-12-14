/* gate: real__agent_auxiliary_client_py___resolve_auto
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_auto" for every input, so the gate read as a gap
 * whatever src/ held. The port is aux__resolve_auto (src/agent/auxiliary_client_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * aux__resolve_auto(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_auto");
        char *r = aux__resolve_auto(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_auto");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
