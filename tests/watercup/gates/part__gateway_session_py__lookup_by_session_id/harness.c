/* gate: part__gateway_session_py__lookup_by_session_id
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "lookup_by_session_id" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/gw_session.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int lookup_by_session_id(const char *session_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s lookup_by_session_id <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("lookup_by_session_id");
        WCUP_VALINT(lookup_by_session_id(argv[i]));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("lookup_by_session_id");
    }
    return 0;
}
