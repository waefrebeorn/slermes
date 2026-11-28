/* gate: _codex_backend_urls(base_url) -> (usage, reset-credits, consume).
 *
 * The previous harness declared this function as returning int and cupped "%d" of it, but the port
 * returns a heap char* -- so every cup hashed a truncated POINTER, and the gate could never match no
 * matter what the port computed. Signature now matches the port.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *agent_account_usage_u_codex_backend_urls(const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = agent_account_usage_u_codex_backend_urls(argv[i]);
        WCUP_VALSTR(r ? r : "[]");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
