/* gate: {'name': 'port__cron_scheduler_provider_py___backoff_wait_seconds', 'subsystem': 'auto', 'kind': 'cup', 'c_src': 'harness.c', 'c_fn': '_backoff_wait_seconds', 'py_module': 'cron/scheduler_provider.py', 'py_fn': '_backoff_wait_seconds', 'inputs': [0.0, 1.5, 3.14159, 1024.0, -2.5], 'extra_src': ['lib/libjson/json.c', 'src/agent/logger.c', 'src/cli/paths.c', 'src/hermes_cli/fs_replace.c', 'src/cron/scheduler_provider_gaps3.c'], 'cflags': ['-I', 'include', '-I', 'lib', '-I', 'lib/libjson', '-I', 'src'], 'classification': 'PORTED'} — GAP sentinel for _backoff_wait_seconds */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

/* The port now exists: cron_scheduler_provider_backoff_wait_seconds(double, int)
 * in src/cron/scheduler_provider.c. This gate was a GAP sentinel.
 *
 * One scalar per case drives the CONSECUTIVE-FAILURE count with the tick interval
 * held at the 60s default, so the five cases walk the healthy branch (cf<=0), the
 * plain first failure, a doubling, and the 15-minute cap:
 *   0 -> 60   1 -> 60   3 -> 240   1024 -> 900   -2 -> 60
 */
double cron_scheduler_provider_backoff_wait_seconds(double interval, int consecutive_failures);

#define GATE_INTERVAL 60.0

static void trace_one(const char *input) {
    int cf = (int)strtod(input, NULL);
    WCUP_BEGIN("_backoff_wait_seconds");
    double wait = cron_scheduler_provider_backoff_wait_seconds(GATE_INTERVAL, cf);
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", wait);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_backoff_wait_seconds");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _backoff_wait_seconds <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
