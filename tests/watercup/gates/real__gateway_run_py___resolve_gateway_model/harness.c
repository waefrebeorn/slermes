/* gate: _resolve_gateway_model */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_resolve_model_core(const json_t *config, int trial_present, const char *trial_str, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_gateway_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rm[512];
        gw_resolve_model_core(json_obj_get(fx, "cfg"), (json_obj_get(fx, "trial_present") && json_obj_get(fx, "trial_present")->type == JSON_BOOL && json_obj_get(fx, "trial_present")->bool_val ? 1 : 0), (json_obj_get(fx, "trial") && json_obj_get(fx, "trial")->type == JSON_STRING ? json_obj_get(fx, "trial")->str_val : NULL), rm, sizeof(rm));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_gateway_model");
    }
    return 0;
}
