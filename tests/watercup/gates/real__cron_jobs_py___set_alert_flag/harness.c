/* gate: _set_alert_flag core -- {"jobs":..,"id":..,"field":..,"value":0/1} pack prior|jobs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_set_alert_flag_core(json_t *jobs, const char *job_id, const char *field,
                                        int value, int *found);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_set_alert_flag");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *fv = fx ? json_obj_get(fx, "field") : NULL;
        json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        int found = 0;
        int prior = (jobs && idv && fv) ? cronjobs_set_alert_flag_core(
            jobs, idv->str_val, fv->str_val,
            (vv && vv->type == JSON_BOOL && vv->bool_val) ? 1 : 0, &found) : 0;
        char *jd = jobs ? json_dumps_default(jobs) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%d|%s", prior, jd ? jd : "null");
        WCUP_VALSTR(pack);
        free(jd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_set_alert_flag");
    }
    return 0;
}
