/* gate: port__gateway_platforms_base_py___unwrap_ephemeral
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_unwrap_ephemeral" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/platforms_base_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * gw_base__unwrap_ephemeral(const char *response, int is_ephemeral, int ttl, int *out_ttl);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _unwrap_ephemeral <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        const char *row3 = argv[2 + (idx + 3) % n];
        WCUP_BEGIN("_unwrap_ephemeral");
        char *r = gw_base__unwrap_ephemeral(argv[i], (int)strtol(row1, NULL, 10), (int)strtol(row2, NULL, 10), (int *)strtol(row3, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_unwrap_ephemeral");
    }
    return 0;
}
