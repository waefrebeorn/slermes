/* gate: claim_job_for_fire core -- fixtures with seams; pack code|job|stored */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_claim_job_for_fire_core(json_t *jobs, const char *job_id,
                                            long long claim_ttl_seconds,
                                            int force, int manual,
                                            const char *occurrence,
                                            long long now_epoch, long long hermes_off,
                                            const char *machine_id, const char *uuid_hex,
                                            int completed_flag, int redelivered_flag,
                                            int return_job, json_t **out_job);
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
        WCUP_BEGIN("claim_job_for_fire");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *out_job = NULL;
        int rc = (jobs && fx) ? cronjobs_claim_job_for_fire_core(jobs,
            jstr(fx, "id"),
            jnum(fx, "ttl") ? jnum(fx, "ttl") : 300,
            jbool(fx, "force"), jbool(fx, "manual"),
            jstr(fx, "occurrence"),
            jnum(fx, "_now"), jnum(fx, "_off"),
            jstr(fx, "_machine") ? jstr(fx, "_machine") : "hostX",
            "1234567890abcdef1234567890abcdef",
            jbool(fx, "_completed"), jbool(fx, "_redelivered"),
            jbool(fx, "return_job"), &out_job) : 0;
        char *od = out_job ? json_dumps_default(out_job) : NULL;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[131072];
        snprintf(pack, sizeof(pack), "%d|%s|%s", rc, od ? od : "null", jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(od); free(jd);
        if (out_job) json_free(out_job);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("claim_job_for_fire");
    }
    return 0;
}
