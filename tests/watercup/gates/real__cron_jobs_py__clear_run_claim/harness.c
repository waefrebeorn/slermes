/* gate: clear_run_claim core */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_clear_run_claim_core(json_t *jobs, const char *job_id);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("clear_run_claim");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "owner") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        json_t *ofv = fx ? json_obj_get(fx, "_off") : NULL;
        int r = (jobs && idv) ? cronjobs_clear_run_claim_core(jobs, idv->str_val) : 0;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d|%s", r, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clear_run_claim");
    }
    return 0;
}
