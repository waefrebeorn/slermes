/* gate: port__gateway_platforms_api_server_py___resolve_request_profile
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_resolve_request_profile" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/api_server_ports.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * aps_resolve_request_profile(const char *path);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _resolve_request_profile <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_resolve_request_profile");
        char *r = aps_resolve_request_profile(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_request_profile");
    }
    return 0;
}
