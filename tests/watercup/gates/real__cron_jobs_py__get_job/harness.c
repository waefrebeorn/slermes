/* gate: get_job core -- fixture {"jobs":[...],"id":..}; pack dump or none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_get_job_core(json_t *jobs, const char *job_id);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *r = (jobs && idv && idv->type == JSON_STRING)
            ? cronjobs_get_job_core(jobs, idv->str_val) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "none");
        free(dump);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_job");
    }
    return 0;
}
