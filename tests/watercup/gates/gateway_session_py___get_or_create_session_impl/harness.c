/* gate: gateway_session_py___get_or_create_session_impl
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_get_or_create_session_impl" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/gw_session.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int get_or_create_session_impl(const char *platform, const char *chat_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _get_or_create_session_impl <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_get_or_create_session_impl");
        WCUP_VALINT(get_or_create_session_impl(argv[i], row1));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_or_create_session_impl");
    }
    return 0;
}
