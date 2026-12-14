/* gate: real__cron_jobs_py__mark_drift_alerted
 *
 * Was a GAP SENTINEL: it returned the literal "mark_drift_alerted" for every input, so the gate read as a gap
 * whatever src/ held. The port is cronjobs_mark_drift_alerted (src/cron/jobs.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool cronjobs_mark_drift_alerted(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mark_drift_alerted");
        bool r = cronjobs_mark_drift_alerted(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("mark_drift_alerted");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
