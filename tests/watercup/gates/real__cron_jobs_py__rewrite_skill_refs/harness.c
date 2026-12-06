/* gate: rewrite_skill_refs core -- fixture {"jobs":..,"consolidated":..,"pruned":..} pack result|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_rewrite_skill_refs_core(json_t *jobs, const json_t *consolidated, const json_t *pruned);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("rewrite_skill_refs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *cons = fx ? json_obj_get(fx, "consolidated") : NULL;
        json_t *pruned = fx ? json_obj_get(fx, "pruned") : NULL;
        json_t *r = jobs ? cronjobs_rewrite_skill_refs_core(jobs, cons, pruned) : NULL;
        char *rd = r ? json_dumps_default(r) : NULL;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%s|%s", rd ? rd : "null", jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(rd); free(jd);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("rewrite_skill_refs");
    }
    return 0;
}
