/* gate: real__agent_credential_persistence_py___fingerprint_value
 *
 * Was a GAP SENTINEL: it returned the literal "_fingerprint_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is fingerprint_value (src/agent/credential_persistence.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fingerprint_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fingerprint_value");
        char *r = fingerprint_value(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_fingerprint_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
