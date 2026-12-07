/* gate: _resolve_strict_vision_backend core -- {"provider":..,"model":..,"present":0/1,"backend_model":..} pack C|model/none| */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_strict_vision_backend_core(const char *provider, const char *model,
                                                     int backend_present, const char *backend_model);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_strict_vision_backend");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "present") : NULL;
        char *rr = auxc_resolve_strict_vision_backend_core(jstrv(fx, "p"), jstrv(fx, "m"),
            pv && pv->type == JSON_BOOL && pv->bool_val ? 1 : 0, jstrv(fx, "backend_model"));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_strict_vision_backend");
    }
    return 0;
}
