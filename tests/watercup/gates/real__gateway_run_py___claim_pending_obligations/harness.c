/* gate: real__gateway_run_py___claim_pending_obligations
 *
 * Was a GAP SENTINEL: it returned the literal "_claim_pending_obligations" for every input, so the gate read as a gap
 * whatever src/ held. The port is grun_u_claim_pending_obligations (src/gateway/run_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * grun_u_claim_pending_obligations(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_claim_pending_obligations");
        char *r = grun_u_claim_pending_obligations(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_claim_pending_obligations");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
