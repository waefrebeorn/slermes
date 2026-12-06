/* gate: pause_job core -- fixture {"jobs":[...],"ref":..,"reason":<any>,"_now":..,"_off":..} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_pause_job_core(json_t *jobs, const char *ref, const json_t *reason_node,
                                       long long now_epoch, long long hermes_off, const char **err_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("pause_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "ref") : NULL;
        json_t *reason = fx ? json_obj_get(fx, "reason") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "_off") : NULL;
        const char *kind = NULL;
        json_t *r = (jobs && rv && rv->type == JSON_STRING)
            ? cronjobs_pause_job_core(jobs, rv->str_val, reason,
                                      nv ? (long long)nv->num_val : 0,
                                      ov ? (long long)ov->num_val : 0, &kind)
            : NULL;
        char pack[65536];
        if (kind) snprintf(pack, sizeof(pack), "raise:%s", kind);
        else if (!r) snprintf(pack, sizeof(pack), "none");
        else {
            char *rd = json_dumps_default(r);
            char *jd = json_dumps_default(jobs);
            snprintf(pack, sizeof(pack), "%s|%s", rd ? rd : "null", jd ? jd : "null");
            free(rd); free(jd);
            json_free(r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("pause_job");
    }
    return 0;
}
