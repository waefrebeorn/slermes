/* gate: port__gateway_config_py___getenv
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_getenv" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/config_ports.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * gwc_getenv(const char *key);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _getenv <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_getenv");
        char *r = gwc_getenv(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_getenv");
    }
    return 0;
}
