/* gate: _get_aux_model_for_provider */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_get_aux_model_for_provider_core(const char *provider_id, int prefer_fast, const char *fast_pick, const char *profile_resolve, const char *profile_default, const char *legacy_pick, int nous_blocked);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_aux_model_for_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_get_aux_model_for_provider_core((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL),
            json_obj_get(fx, "prefer_fast") && json_obj_get(fx, "prefer_fast")->type == JSON_BOOL && json_obj_get(fx, "prefer_fast")->bool_val ? 1 : 0,
            (json_obj_get(fx, "fast") && json_obj_get(fx, "fast")->type == JSON_STRING ? json_obj_get(fx, "fast")->str_val : NULL), (json_obj_get(fx, "resolve") && json_obj_get(fx, "resolve")->type == JSON_STRING ? json_obj_get(fx, "resolve")->str_val : NULL), (json_obj_get(fx, "default") && json_obj_get(fx, "default")->type == JSON_STRING ? json_obj_get(fx, "default")->str_val : NULL), (json_obj_get(fx, "legacy") && json_obj_get(fx, "legacy")->type == JSON_STRING ? json_obj_get(fx, "legacy")->str_val : NULL),
            json_obj_get(fx, "blocked") && json_obj_get(fx, "blocked")->type == JSON_BOOL && json_obj_get(fx, "blocked")->bool_val ? 1 : 0);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_aux_model_for_provider");
    }
    return 0;
}
