/* gate: port__hermes_cli_auth_py___xai_oauth_state_from_store
 *
 * Was a GAP SENTINEL: it returned the literal "_xai_oauth_state_from_store" for every input, so the gate read as a gap
 * whatever src/ held. The port is ath_xai_oauth_state_from_store (src/hermes_cli/auth_helpers2.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ath_xai_oauth_state_from_store(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_xai_oauth_state_from_store");
        char *r = ath_xai_oauth_state_from_store(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_xai_oauth_state_from_store");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
