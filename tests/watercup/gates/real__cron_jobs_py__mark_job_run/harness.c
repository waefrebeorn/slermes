/* gate: mark_job_run core -- fixtures with seams; pack ok|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_mark_job_run_core(json_t *jobs, const char *job_id,
                                      int success,
                                      const json_t *error_node, const json_t *delivery_error_node,
                                      const char *status,
                                      const char *expected_fire_owner,
                                      const char *execution_id,
                                      const json_t *replayable,
                                      int ladder_rung,
                                      long long now_epoch, long long hermes_off,
                                      int *found);
static int jbool(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}
static long long jnum(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0;
}
static const char *jstr(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mark_job_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        int found = 0;
        int ok = (jobs && fx) ? cronjobs_mark_job_run_core(jobs,
            jstr(fx, "id"), jbool(fx, "success"),
            json_obj_get(fx, "error"), json_obj_get(fx, "delivery_error"),
            jstr(fx, "status"), jstr(fx, "expected_owner"), jstr(fx, "execution_id"),
            json_obj_get(fx, "_replayable"), jbool(fx, "ladder_rung"),
            jnum(fx, "_now"), jnum(fx, "_off"), &found) : 0;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[131072];
        snprintf(pack, sizeof(pack), "%d|%s", ok, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("mark_job_run");
    }
    return 0;
}
