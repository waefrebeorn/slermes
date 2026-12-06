/* gate: referenced_skill_names core -- fixture {"jobs":[...]} pack sorted dump */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_referenced_skill_names_core(json_t *jobs);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("referenced_skill_names");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *r = jobs ? cronjobs_referenced_skill_names_core(jobs) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "null");
        free(dump);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("referenced_skill_names");
    }
    return 0;
}
