/* gate: port__hermes_cli_auth_py___codex_pool_rate_limit_status
 *
 * Was a GAP SENTINEL: it returned the literal "_codex_pool_rate_limit_status" for every input, so the gate read as a gap
 * whatever src/ held. The port is ath_codex_pool_rate_limit_status (src/hermes_cli/auth_helpers2.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ath_codex_pool_rate_limit_status(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_codex_pool_rate_limit_status");
        char *r = ath_codex_pool_rate_limit_status(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_codex_pool_rate_limit_status");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
