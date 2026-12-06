/* gate: _normalize_resolved_model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_normalize_resolved_model_core(const char *model, const char *normalized, int seam_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_resolved_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *nv = fx ? json_obj_get(fx, "normalized") : NULL;
        int seam_ok = !(nv && nv->type == JSON_BOOL && !nv->bool_val);
        const char *norm_s = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
        char *rr = auxc_normalize_resolved_model_core((json_obj_get(fx, "m") && json_obj_get(fx, "m")->type == JSON_STRING ? json_obj_get(fx, "m")->str_val : NULL), norm_s, seam_ok);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_resolved_model");
    }
    return 0;
}
