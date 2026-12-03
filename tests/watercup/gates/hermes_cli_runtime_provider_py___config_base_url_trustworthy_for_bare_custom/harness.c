/* gate: hermes_cli_runtime_provider_py___config_base_url_trustworthy_for_bare_custom
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_config_base_url_trustworthy_for_bare_custom" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/runtime_provider.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool config_base_url_trustworthy_for_bare_custom(const char *cfg_base_url,
                                                  const char *cfg_provider);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _config_base_url_trustworthy_for_bare_custom <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_config_base_url_trustworthy_for_bare_custom");
        int r = (int)config_base_url_trustworthy_for_bare_custom(argv[i], row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_config_base_url_trustworthy_for_bare_custom");
    }
    return 0;
}
