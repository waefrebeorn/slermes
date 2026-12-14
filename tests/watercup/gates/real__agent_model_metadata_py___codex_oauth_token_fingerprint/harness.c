/* gate: real__agent_model_metadata_py___codex_oauth_token_fingerprint
 *
 * Was a GAP SENTINEL: it returned the literal "_codex_oauth_token_fingerprint" for every input, so the gate read as a gap
 * whatever src/ held. The port is agent_model_metadata_u_codex_oauth_token_fingerprint (src/agent/model_metadata.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * agent_model_metadata_u_codex_oauth_token_fingerprint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_codex_oauth_token_fingerprint");
        char *r = agent_model_metadata_u_codex_oauth_token_fingerprint(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_codex_oauth_token_fingerprint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
