/* gate: resolve_job_ref core -- fixture {"jobs":[...],"ref":..}; pack dump/none/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_resolve_job_ref_core(json_t *jobs, const char *ref, const char **err_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_job_ref");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "ref") : NULL;
        const char *kind = NULL;
        json_t *r = (jobs && rv && rv->type == JSON_STRING)
            ? cronjobs_resolve_job_ref_core(jobs, rv->str_val, &kind) : NULL;
        char pack[32768];
        if (kind) snprintf(pack, sizeof(pack), "raise:%s", kind);
        else {
            char *dump = r ? json_dumps_default(r) : NULL;
            snprintf(pack, sizeof(pack), "%s", dump ? dump : "none");
            free(dump);
            if (r) json_free(r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_job_ref");
    }
    return 0;
}
