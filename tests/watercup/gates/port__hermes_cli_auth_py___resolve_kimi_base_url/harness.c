/* gate: port__hermes_cli_auth_py___resolve_kimi_base_url
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_resolve_kimi_base_url" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\auth.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * resolve_kimi_base_url(const char *api_key, const char *default_url, const char *env_override);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _resolve_kimi_base_url <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        const char *a2 = strcmp(argv[2 + (idx + 2) % n], "NULL") ? argv[2 + (idx + 2) % n] : NULL;
        WCUP_BEGIN("_resolve_kimi_base_url");
        char *r = resolve_kimi_base_url(a0, a1, a2);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_kimi_base_url");
    }
    return 0;
}
