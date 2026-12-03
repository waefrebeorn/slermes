/* gate: port__agent_verification_stop_py___workspace_has_runnable_recipe
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_workspace_has_runnable_recipe" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/verification_stop_helpers.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool verification_stop_workspace_has_runnable_recipe(const char *root);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _workspace_has_runnable_recipe <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_workspace_has_runnable_recipe");
        int r = (int)verification_stop_workspace_has_runnable_recipe(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_workspace_has_runnable_recipe");
    }
    return 0;
}
