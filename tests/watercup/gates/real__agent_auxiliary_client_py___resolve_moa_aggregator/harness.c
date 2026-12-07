/* gate: _resolve_moa_aggregator */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_moa_aggregator_core(const json_t *moa_cfg, const char *preset_name);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_moa_aggregator");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_resolve_moa_aggregator_core(json_obj_get(fx, "cfg"), (json_obj_get(fx, "preset") && json_obj_get(fx, "preset")->type == JSON_STRING ? json_obj_get(fx, "preset")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_moa_aggregator");
    }
    return 0;
}
