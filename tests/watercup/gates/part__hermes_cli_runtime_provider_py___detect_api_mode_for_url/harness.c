/* gate: part__hermes_cli_runtime_provider_py___detect_api_mode_for_url
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_detect_api_mode_for_url" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/provider_registry.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * provider_detect_api_mode_for_url(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _detect_api_mode_for_url <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_detect_api_mode_for_url");
        char *r = provider_detect_api_mode_for_url(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_detect_api_mode_for_url");
    }
    return 0;
}
