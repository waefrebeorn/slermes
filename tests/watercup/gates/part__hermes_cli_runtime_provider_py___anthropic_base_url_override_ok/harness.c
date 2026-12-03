/* gate: part__hermes_cli_runtime_provider_py___anthropic_base_url_override_ok
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_anthropic_base_url_override_ok" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/provider_registry.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool provider_anthropic_base_url_override_ok(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _anthropic_base_url_override_ok <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_anthropic_base_url_override_ok");
        int r = (int)provider_anthropic_base_url_override_ok(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_anthropic_base_url_override_ok");
    }
    return 0;
}
