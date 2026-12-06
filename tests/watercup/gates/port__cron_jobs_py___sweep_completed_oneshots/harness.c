/* gate: _sweep_completed_oneshots core -- {"jobs": [...raw...], "now": epoch, "retention": days, "_off": secs} pack removed|jobs|removed_ids */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool sweep_completed_oneshots_core(json_t *raw_jobs, long long now_epoch,
                                          double retention_days, long long hermes_off,
                                          json_t *removed_ids);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sweep_completed_oneshots");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "retention") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "_off") : NULL;
        json_t *removed = json_array();
        bool rem = jobs ? sweep_completed_oneshots_core(jobs,
            nv ? (long long)nv->num_val : 0,
            rv ? rv->num_val : 0.0,
            ov ? (long long)ov->num_val : 0, removed) : false;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char *rd = json_dumps_default(removed);
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d|%s|%s", rem ? 1 : 0, jd ? jd : "null", rd ? rd : "null");
        WCUP_VALSTR(pack);
        free(jd); free(rd);
        json_free(removed);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sweep_completed_oneshots");
    }
    return 0;
}
