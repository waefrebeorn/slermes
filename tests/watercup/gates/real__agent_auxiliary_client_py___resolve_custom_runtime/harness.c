/* gate: _resolve_custom_runtime core -- {"runtime": {..}|null, "auth_error":0/1, "scoped_base":..|null, "scoped_key":..|null} pack base|key|mode */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_custom_runtime_core(const json_t *runtime_or_null, int auth_error,
                                              const char *scoped_base, const char *scoped_key);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_custom_runtime");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *rt = fx ? json_obj_get(fx, "runtime") : NULL;
        json_t *av = fx ? json_obj_get(fx, "auth_error") : NULL;
        char *rr = auxc_resolve_custom_runtime_core(rt && rt->type == JSON_OBJECT ? rt : NULL,
            av && av->type == JSON_BOOL && av->bool_val ? 1 : 0,
            jstrv(fx, "scoped_base"), jstrv(fx, "scoped_key"));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_custom_runtime");
    }
    return 0;
}
