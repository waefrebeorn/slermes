/* gate: port__gateway_platforms_msgraph_webhook_py___string_or_none
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_string_or_none" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/msgraph_webhook_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * msgraph_string_or_none(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _string_or_none <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_string_or_none");
        char *r = msgraph_string_or_none(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_string_or_none");
    }
    return 0;
}
