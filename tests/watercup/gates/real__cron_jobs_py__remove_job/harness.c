/* gate: remove_job core -- fixture {"jobs":[...],"ref":..}; pack "<removed>|<jobs>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_remove_job_core(json_t *jobs, const char *ref, const char **err_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("remove_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "ref") : NULL;
        const char *kind = NULL;
        int removed = (jobs && rv && rv->type == JSON_STRING)
            ? cronjobs_remove_job_core(jobs, rv->str_val, &kind) : 0;
        char pack[65536];
        if (kind) snprintf(pack, sizeof(pack), "raise:%s", kind);
        else {
            char *dump = jobs ? json_dumps_default(jobs) : NULL;
            snprintf(pack, sizeof(pack), "%d|%s", removed > 0 ? 1 : 0, dump ? dump : "null");
            free(dump);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("remove_job");
    }
    return 0;
}
