/* gate: real__agent_retry_utils_py___error_text
 *
 * Was a GAP SENTINEL: it returned the literal "_error_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is rtu_error_text (src/agent/retry_utils_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * rtu_error_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_error_text");
        char *r = rtu_error_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_error_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
