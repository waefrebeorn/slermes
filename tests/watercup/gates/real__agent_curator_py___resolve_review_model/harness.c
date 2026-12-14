/* gate: real__agent_curator_py___resolve_review_model
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_review_model" for every input, so the gate read as a gap
 * whatever src/ held. The port is cur_resolve_review_model (src/agent/curator_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cur_resolve_review_model(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_review_model");
        char *r = cur_resolve_review_model(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_review_model");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
