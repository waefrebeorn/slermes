/* gate: _fast_lane_config_fields */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_fast_lane_config_fields_core(const json_t *config, char *prov, size_t psz, char *model, size_t msz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fast_lane_config_fields");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char prov[256], model[512];
        char *rr = auxc_fast_lane_config_fields_core(json_obj_get(fx, "cfg"), prov, sizeof(prov), model, sizeof(model));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fast_lane_config_fields");
    }
    return 0;
}
