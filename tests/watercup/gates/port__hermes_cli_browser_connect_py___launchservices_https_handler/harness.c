/* gate: port__hermes_cli_browser_connect_py___launchservices_https_handler
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_launchservices_https_handler" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/browser_connect_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * launchservices_https_handler(const char *dump);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _launchservices_https_handler <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_launchservices_https_handler");
        char *r = launchservices_https_handler(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_launchservices_https_handler");
    }
    return 0;
}
