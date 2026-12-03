/* gate: part__hermes_cli_runtime_provider_py___host_derived_api_key
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_host_derived_api_key" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/provider_registry.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * provider_host_derived_api_key(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _host_derived_api_key <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_host_derived_api_key");
        char *r = provider_host_derived_api_key(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_host_derived_api_key");
    }
    return 0;
}
