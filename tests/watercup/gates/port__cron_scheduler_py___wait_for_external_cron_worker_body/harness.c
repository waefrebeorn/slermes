/* gate: port__cron_scheduler_py___wait_for_external_cron_worker_body
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_wait_for_external_cron_worker_body" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/cron/scheduler_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * wait_for_external_cron_worker_body(const char *payload);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _wait_for_external_cron_worker_body <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_wait_for_external_cron_worker_body");
        char *r = wait_for_external_cron_worker_body(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wait_for_external_cron_worker_body");
    }
    return 0;
}
