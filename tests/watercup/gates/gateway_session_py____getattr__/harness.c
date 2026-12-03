/* gate: gateway_session_py____getattr__
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_session_dunder_getattr" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/gw_session.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool session_dunder_getattr(const char *name);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _session_dunder_getattr <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_session_dunder_getattr");
        int r = (int)session_dunder_getattr(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_dunder_getattr");
    }
    return 0;
}
