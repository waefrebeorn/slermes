/* gate: auxiliary_max_tokens_param */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_max_tokens_param_core(long value, const char *model, const char *custom_base, int scoped_key_present, int nous_auth_present, int route_is_mct, int model_forces);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("auxiliary_max_tokens_param");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_max_tokens_param_core(json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? (long)json_obj_get(fx, "value")->num_val : 0,
            (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL), (json_obj_get(fx, "custom_base") && json_obj_get(fx, "custom_base")->type == JSON_STRING ? json_obj_get(fx, "custom_base")->str_val : NULL),
            json_obj_get(fx, "scoped") && json_obj_get(fx, "scoped")->type == JSON_BOOL && json_obj_get(fx, "scoped")->bool_val ? 1 : 0,
            json_obj_get(fx, "nous_auth") && json_obj_get(fx, "nous_auth")->type == JSON_BOOL && json_obj_get(fx, "nous_auth")->bool_val ? 1 : 0,
            json_obj_get(fx, "route_mct") && json_obj_get(fx, "route_mct")->type == JSON_BOOL && json_obj_get(fx, "route_mct")->bool_val ? 1 : 0,
            json_obj_get(fx, "forces") && json_obj_get(fx, "forces")->type == JSON_BOOL && json_obj_get(fx, "forces")->bool_val ? 1 : 0);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("auxiliary_max_tokens_param");
    }
    return 0;
}
