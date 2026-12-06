/* gate: _validate_dashboard_cron_effective_job
 *
 * LIVE raises HTTPException(400, detail=...); the C entry returns bool plus status/detail out-params. The cup
 * carries ok + status + the detail TEXT, so a right status with a different message is not a pass -- these
 * strings are what the dashboard shows the user.
 *
 * Probe fixtures: a whitespace-only prompt (must fail -- _cron_optional_text strips), and container-typed
 * no_agent ([], [1]) where Python truthiness differs from a naive C check.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern bool ws_cron_validate_effective_job(const json_t *job, int *status, char **detail);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <job json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *job = json_parse(argv[i], NULL);
        int status = 0;
        char *detail = NULL;
        WCUP_BEGIN("_validate_dashboard_cron_effective_job");
        bool ok = ws_cron_validate_effective_job(job, &status, &detail);
        char line[512];
        snprintf(line, sizeof line, "ok=%d;status=%d;d=%s", ok ? 1 : 0, status, detail ? detail : "");
        WCUP_VALSTR(line);
        free(detail);
        if (job) json_free(job);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_dashboard_cron_effective_job");
    }
    return 0;
}
