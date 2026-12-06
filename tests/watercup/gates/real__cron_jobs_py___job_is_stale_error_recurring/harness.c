/* gate: _job_is_stale_error_recurring -- {"job":..,"now":epoch} pack 1/0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_job_is_stale_error_recurring(json_t *job, const json_t *schedule, time_t now);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_job_is_stale_error_recurring");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *job = fx ? json_obj_get(fx, "job") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        json_t *sched = job ? json_obj_get(job, "schedule") : NULL;
        int r = (job && sched) ? (cronjobs_job_is_stale_error_recurring(job, sched, nv ? (time_t)nv->num_val : 0) ? 1 : 0) : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_job_is_stale_error_recurring");
    }
    return 0;
}
