/* gate: agent_redact_py___looks_like_opaque_credential
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_looks_like_opaque_credential" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/redact_gaps.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int looks_like_opaque_credential(const char *val);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _looks_like_opaque_credential <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_like_opaque_credential");
        int r = (int)looks_like_opaque_credential(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_opaque_credential");
    }
    return 0;
}
