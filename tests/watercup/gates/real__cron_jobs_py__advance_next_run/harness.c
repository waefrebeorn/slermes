/* gate: advance_next_run core -- {"jobs":..,"ids":[..],"_now":..,"_off":..} pack count|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_advance_next_runs_core(json_t *jobs, const json_t *ids,
                                           long long now_epoch, long long hermes_off);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("advance_next_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *ids = fx ? json_obj_get(fx, "ids") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "_off") : NULL;
        int n = jobs && ids ? cronjobs_advance_next_runs_core(jobs, ids,
            nv ? (long long)nv->num_val : 0, ov ? (long long)ov->num_val : 0) : 0;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d|%s", n, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("advance_next_run");
    }
    return 0;
}
