/* gate: _recoverable_oneshot_run_at core -- {"schedule":..,"last":..|null,"_now":..,"_off":..,"_pin":..} pack run_at/none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_recoverable_oneshot_run_at_core(const json_t *schedule,
                                                      long long now_epoch, long long hermes_off,
                                                      long long pin_off,
                                                      const char *last_run_at);
static long long jnum(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_recoverable_oneshot_run_at");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sched = fx ? json_obj_get(fx, "schedule") : NULL;
        json_t *lv = fx ? json_obj_get(fx, "last") : NULL;
        char *r = sched ? cronjobs_recoverable_oneshot_run_at_core(sched,
            jnum(fx, "_now"), jnum(fx, "_off"), jnum(fx, "_pin"),
            lv && lv->type == JSON_STRING ? lv->str_val : NULL) : NULL;
        WCUP_VALSTR(r ? r : "none");
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_recoverable_oneshot_run_at");
    }
    return 0;
}
