/* gate: real__cron_scheduler_py___normalize_deliver_value
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_deliver_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is scheduler_normalize_deliver_value (src/cron/scheduler_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * scheduler_normalize_deliver_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_deliver_value");
        char *r = scheduler_normalize_deliver_value(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_deliver_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
