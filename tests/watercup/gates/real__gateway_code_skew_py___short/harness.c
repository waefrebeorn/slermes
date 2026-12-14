/* gate: real__gateway_code_skew_py___short
 *
 * Was a GAP SENTINEL: it returned the literal "_short" for every input, so the gate read as a gap
 * whatever src/ held. The port is csk_short (src/gateway/code_skew_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * csk_short(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_short");
        char *r = csk_short(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_short");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
