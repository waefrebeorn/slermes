/* gate: _stored_wall_clock_is_future core */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_stored_wall_clock_is_future_core(long long stored_epoch, long long stored_off, int stored_aware,
                                                     long long current_epoch, long long current_off, int current_aware);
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
        WCUP_BEGIN("_stored_wall_clock_is_future");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = cronjobs_stored_wall_clock_is_future_core(jnum(fx, "se"), jnum(fx, "so"), jbool(fx, "sa"),
                                                          jnum(fx, "ce"), jnum(fx, "co"), jbool(fx, "ca"));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stored_wall_clock_is_future");
    }
    return 0;
}
