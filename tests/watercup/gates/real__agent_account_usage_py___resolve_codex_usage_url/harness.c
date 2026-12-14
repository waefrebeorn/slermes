/* gate: real__agent_account_usage_py___resolve_codex_usage_url
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_codex_usage_url" for every input, so the gate read as a gap
 * whatever src/ held. The port is acu_resolve_codex_usage_url (src/agent/account_usage_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * acu_resolve_codex_usage_url(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_codex_usage_url");
        char *r = acu_resolve_codex_usage_url(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_codex_usage_url");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
