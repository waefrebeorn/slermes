/* gate: port__gateway_response_filters_py___canonical_silence_candidate
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_canonical_silence_candidate" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/response_filters.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * cli_gateway_response_filters__canonical_silence_candidate(const char *text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _canonical_silence_candidate <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_canonical_silence_candidate");
        char *r = cli_gateway_response_filters__canonical_silence_candidate(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_canonical_silence_candidate");
    }
    return 0;
}
