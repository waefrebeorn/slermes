/* gate: _compression_threshold_for_model core -- {"m":..,"p":..,"allow":0/1} pack %g/none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern double auxc_compression_threshold_for_model_p(const char *model, const char *provider, int allow_autoraise);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compression_threshold_for_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *av = fx ? json_obj_get(fx, "allow") : NULL;
        double r = auxc_compression_threshold_for_model_p(jstrv(fx, "m"), jstrv(fx, "p"),
            (av && av->type == JSON_BOOL && av->bool_val) ? 1 : 0);
        char pack[64];
        if (r < 0) snprintf(pack, sizeof(pack), "none");
        else snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compression_threshold_for_model");
    }
    return 0;
}
