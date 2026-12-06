/* gate: _fast_model_from_catalog */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_fast_model_from_catalog_core(const json_t *catalog_ids);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fast_model_from_catalog");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "catalog") : NULL;
        char *rr = auxc_fast_model_from_catalog_core(cv);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fast_model_from_catalog");
    }
    return 0;
}
