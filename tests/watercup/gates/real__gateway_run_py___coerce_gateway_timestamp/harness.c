/* gate: _coerce_gateway_timestamp */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_coerce_timestamp_core(int kind, double num, const char *str, double *out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_gateway_timestamp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        int kind = 0;
        double num = 0.0;
        const char *s = NULL;
        if (vv) {
            if (vv->type == JSON_NUMBER) { kind = 2; num = vv->num_val; }
            else if (vv->type == JSON_BOOL) kind = 1;
            else if (vv->type == JSON_STRING) { kind = 3; s = vv->str_val; }
        }
        double outv = 0.0;
        int ok = gw_coerce_timestamp_core(kind, num, s, &outv);
        char pack[128];
        if (ok) snprintf(pack, sizeof(pack), "%g", outv); else snprintf(pack, sizeof(pack), "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_gateway_timestamp");
    }
    return 0;
}
