/* gate: _refresh_nous_recommended_model core -- {"vision":0/1,"stale":..|null,"fresh":..|null} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_refresh_nous_recommended_model_core(int vision, const char *stale_model, const char *fresh_seam);
static int jboolv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_refresh_nous_recommended_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_refresh_nous_recommended_model_core(jboolv(fx, "vision"), jstrv(fx, "stale"), jstrv(fx, "fresh"));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_refresh_nous_recommended_model");
    }
    return 0;
}
