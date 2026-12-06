/* gate: note_fire_forward_failure core -- {"jobs":..,"id":..,"detail":..,"_now":..,"_off":..} pack found|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_note_fire_forward_failure_core(json_t *jobs, const char *job_id,
                                                   const json_t *detail_node,
                                                   long long now_epoch, long long hermes_off);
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
        WCUP_BEGIN("note_fire_forward_failure");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        int found = (jobs && fx) ? cronjobs_note_fire_forward_failure_core(jobs, jstr(fx, "id"),
            json_obj_get(fx, "detail"), jnum(fx, "_now"), jnum(fx, "_off")) : 0;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d|%s", found, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("note_fire_forward_failure");
    }
    return 0;
}
