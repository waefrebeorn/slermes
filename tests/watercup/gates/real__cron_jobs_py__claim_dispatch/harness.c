/* gate: claim_dispatch core -- {"jobs":..,"id":..} pack result-action|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_claim_dispatch_core(json_t *jobs, const char *job_id, int *action);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("claim_dispatch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        int action = -1;
        int r = (jobs && idv && idv->type == JSON_STRING)
            ? cronjobs_claim_dispatch_core(jobs, idv->str_val, &action) : 1;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d:%d|%s", r, action, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("claim_dispatch");
    }
    return 0;
}
