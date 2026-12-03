/* gate: port__hermes_cli_observability_shared_metrics_contract_py__tool_approval_outcome
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "tool_approval_outcome" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\observability\smc_event_extractors.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * smc_tool_approval_outcome(const char *choice);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s tool_approval_outcome <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("tool_approval_outcome");
        char *r = smc_tool_approval_outcome(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("tool_approval_outcome");
    }
    return 0;
}
