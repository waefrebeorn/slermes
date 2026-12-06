/* gate: get_due_jobs core -- pack due|raw */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_get_due_jobs_core(json_t *raw_jobs, long long now_epoch, long long hermes_off,
                                          const char *machine_id, double run_claim_ttl,
                                          double retention_days, int catch_up_config,
                                          const char *cron_dir, const json_t *running_ids,
                                          const char *uuid_seed);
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
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_due_jobs");
        remove("cron/persisted_error_recoveries.jsonl");
        remove("cron/timezone_migration_catchups.jsonl");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *running = fx ? json_obj_get(fx, "running") : NULL;
        json_t *ccv = fx ? json_obj_get(fx, "_catchup") : NULL;
        json_t *due = jobs ? cronjobs_get_due_jobs_core(jobs,
            jnum(fx, "_now"), jnum(fx, "_off"),
            jstr(fx, "_machine") ? jstr(fx, "_machine") : "hostX",
            (double)jnum(fx, "_ttl"),
            (double)jnum(fx, "_retention"),
            (ccv && ccv->type == JSON_BOOL && ccv->bool_val) ? 1 : 0,
            "cron", running, jstr(fx, "_uuid")) : NULL;
        char *dd = due ? json_dumps_default(due) : NULL;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[262144];
        snprintf(pack, sizeof(pack), "%s|%s", dd ? dd : "null", jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(dd); free(jd);
        if (due) if (due) json_free(due);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_due_jobs");
    }
    return 0;
}
