/* gate: list_jobs core -- fixture {"jobs":[...],"include":0/1}; pack dump */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_list_jobs_core(json_t *jobs, int include_disabled);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("list_jobs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *inc = fx ? json_obj_get(fx, "include") : NULL;
        json_t *r = jobs ? cronjobs_list_jobs_core(jobs, (inc && inc->type == JSON_BOOL && inc->bool_val) ? 1 : 0) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "null");
        free(dump);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("list_jobs");
    }
    return 0;
}
