/* gate: real__gateway_lifecycle_ledger_py__read_prior_exit_label
 *
 * Was a GAP SENTINEL: it returned the literal "read_prior_exit_label" for every input, so the gate read as a gap
 * whatever src/ held. The port is llg_read_prior_exit_label (src/gateway/lifecycle_ledger.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * llg_read_prior_exit_label(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("read_prior_exit_label");
        char *r = llg_read_prior_exit_label(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("read_prior_exit_label");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
