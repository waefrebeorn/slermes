/* gate: agent_account_usage_py___resolve_codex_usage_credentials — traced copy of agent_account_usage_u_resolve_codex_usage_credentials */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int agent_account_usage_u_resolve_codex_usage_credentials(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("agent_account_usage_u_resolve_codex_usage_credentials");
    int result = agent_account_usage_u_resolve_codex_usage_credentials(input);
    WCUP_VALINT(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("agent_account_usage_u_resolve_codex_usage_credentials");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s agent_account_usage_u_resolve_codex_usage_credentials <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one((strcmp(argv[i], "NULL") == 0 ? NULL : argv[i]));
    }
    return 0;
}
