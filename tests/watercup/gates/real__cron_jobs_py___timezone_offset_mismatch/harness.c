/* gate: _timezone_offset_mismatch core -- {"so":..,"sa":0/1,"co":..,"ca":0/1} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_timezone_offset_mismatch_core(long long stored_off, int stored_aware,
                                                  long long current_off, int current_aware);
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
        WCUP_BEGIN("_timezone_offset_mismatch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = cronjobs_timezone_offset_mismatch_core(jnum(fx, "so"), jbool(fx, "sa"),
                                                       jnum(fx, "co"), jbool(fx, "ca"));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_timezone_offset_mismatch");
    }
    return 0;
}
