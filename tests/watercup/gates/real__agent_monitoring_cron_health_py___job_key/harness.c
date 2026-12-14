/* gate: real__agent_monitoring_cron_health_py___job_key
 *
 * Was a GAP SENTINEL: it returned the literal "_job_key" for every input, so the gate read as a gap
 * whatever src/ held. The port is cron_job_key (src/agent/monitoring/cron_health.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cron_job_key(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_job_key");
        char *r = cron_job_key(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_job_key");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
