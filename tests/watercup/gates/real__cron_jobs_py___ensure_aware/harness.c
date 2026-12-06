/* gate: _ensure_aware core -- {"epoch":..,"aware":0/1,"from":..,"target":..} pack epoch|wall */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_ensure_aware_core(long long wall_or_epoch, int aware, long long from_off,
                                       long long target_off, long long *epoch_out, long long *wall_out);
static long long jnum(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0;
}
static int jbool(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_aware");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        long long eo = 0, wo = 0;
        cronjobs_ensure_aware_core(jnum(fx, "epoch"), jbool(fx, "aware"), jnum(fx, "from"), jnum(fx, "target"), &eo, &wo);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld|%lld", eo, wo);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_aware");
    }
    return 0;
}
