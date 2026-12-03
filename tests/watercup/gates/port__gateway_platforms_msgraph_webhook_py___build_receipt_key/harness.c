/* gate: port__gateway_platforms_msgraph_webhook_py___build_receipt_key
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_build_receipt_key" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/msgraph_webhook_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * msgraph_build_receipt_key(const char *tenant, const char *resource, const char *event);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _build_receipt_key <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        WCUP_BEGIN("_build_receipt_key");
        char *r = msgraph_build_receipt_key(argv[i], row1, row2);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_receipt_key");
    }
    return 0;
}
