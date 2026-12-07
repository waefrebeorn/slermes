/* gate: get_available_vision_backends core -- {"main":..,"main_strict":0/1,"main_resolve":0/1,"strict":{..}} pack dump */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_get_available_vision_backends_core(const char *main_provider,
                                                     int main_strict_ok, int main_resolve_ok,
                                                     const json_t *strict_ok_map);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
static int jboolv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_available_vision_backends");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_get_available_vision_backends_core(jstrv(fx, "main"),
            jboolv(fx, "main_strict"), jboolv(fx, "main_resolve"),
            json_obj_get(fx, "strict"));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_available_vision_backends");
    }
    return 0;
}
