/* gate: port__hermes_cli_provider_catalog_py__tab_for_auth_type
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "tab_for_auth_type" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\provider_catalog.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * provider_catalog_tab_for_auth_type(const char *auth_type);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s tab_for_auth_type <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("tab_for_auth_type");
        char *r = provider_catalog_tab_for_auth_type(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("tab_for_auth_type");
    }
    return 0;
}
