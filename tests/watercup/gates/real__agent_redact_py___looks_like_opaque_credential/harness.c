/* gate: real__agent_redact_py___looks_like_opaque_credential -- real port, single argument.
 *
 * The C existed all along (src/agent/redact_gaps.c:49) and is correct; the gate was a GAP sentinel, so a correct
 * implementation was being recorded as missing.
 *
 * Fixtures are ASCII on purpose: this harness receives argv through main(), which on Windows is ANSI, so the
 * UTF-8 sequence for the «redacted: prefix (C2 AB) arrives mangled. That path is covered instead by
 * tests/test_opaque_credential_parity.py, which feeds raw bytes through a file. Fixtures here exercise the
 * length/class ladder, which is where a regression would actually show.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int looks_like_opaque_credential(const char *val);

static void trace_one(const char *input) {
    WCUP_BEGIN("looks_like_opaque_credential");
    int r = looks_like_opaque_credential(input);
    WCUP_VALSTR(r ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("looks_like_opaque_credential");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s looks_like_opaque_credential <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
