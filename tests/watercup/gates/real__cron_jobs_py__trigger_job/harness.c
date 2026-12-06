/* gate: trigger_job core -- {"jobs":..,"id":..,"extra_prompt":..,"_now":..,"_off":..} pack result|jobs/none/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_trigger_job_core(json_t *jobs, const char *job_id,
                                         const json_t *extra_prompt_node,
                                         long long now_epoch, long long hermes_off,
                                         const char **err_kind);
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
        WCUP_BEGIN("trigger_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        const char *kind = NULL;
        json_t *r = (jobs && fx) ? cronjobs_trigger_job_core(jobs, jstr(fx, "id"),
            json_obj_get(fx, "extra_prompt"), jnum(fx, "_now"), jnum(fx, "_off"), &kind) : NULL;
        char pack[131072];
        if (kind) {
            snprintf(pack, sizeof(pack), "raise:%s", kind);
        } else if (!r) {
            snprintf(pack, sizeof(pack), "none");
        } else {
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
        WCUP_END("trigger_job");
    }
    return 0;
}
