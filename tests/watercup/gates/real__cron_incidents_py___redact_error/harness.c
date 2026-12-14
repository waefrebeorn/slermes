/* gate: real__cron_incidents_py___redact_error
 *
 * Was a GAP SENTINEL: it returned the literal "_redact_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is redact_error (src/cron/incidents_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * redact_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_error");
        char *r = redact_error(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_redact_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
