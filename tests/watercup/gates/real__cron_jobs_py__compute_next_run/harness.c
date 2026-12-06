/* gate: compute_next_run core -- {"schedule":..,"last":..|null,"tz":"UTC"|null,"_now":..,"_off":..} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_compute_next_run_core(const json_t *schedule, const char *last_run_at,
                                            long long now_epoch, long long hermes_off,
                                            long long pin_off);
static long long jnum(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("compute_next_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sched = fx ? json_obj_get(fx, "schedule") : NULL;
        json_t *lv = fx ? json_obj_get(fx, "last") : NULL;
        json_t *tzv = fx ? json_obj_get(fx, "tz") : NULL;
        long long off = jnum(fx, "_off");
        long long pin = (tzv && tzv->type == JSON_STRING && tzv->str_val && strcmp(tzv->str_val, "UTC") == 0) ? 0 : off;
        char *r = sched ? cronjobs_compute_next_run_core(sched,
            lv && lv->type == JSON_STRING ? lv->str_val : NULL,
            jnum(fx, "_now"), off, pin) : NULL;
        WCUP_VALSTR(r ? r : "none");
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("compute_next_run");
    }
    return 0;
}
