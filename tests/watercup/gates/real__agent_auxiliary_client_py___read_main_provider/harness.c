/* gate: _read_main_provider field core */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_read_main_field_core(const json_t *runtime, const json_t *cfg,
                                       const char *field, int lower);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_main_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *rt = fx ? json_obj_get(fx, "runtime") : NULL;
        json_t *cfg = fx ? json_obj_get(fx, "cfg") : NULL;
        char *rr = auxc_read_main_field_core(rt, cfg, "provider", 1);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_main_provider");
    }
    return 0;
}
