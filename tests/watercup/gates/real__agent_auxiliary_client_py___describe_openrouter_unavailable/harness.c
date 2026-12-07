/* gate: _describe_openrouter_unavailable */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_describe_openrouter_unavailable_core(int free_only, const char *cfg_model, const char *model_arg, int pool_present, int entry_present, int entry_key_present, int scoped_key_present);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_describe_openrouter_unavailable");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_describe_openrouter_unavailable_core(
            json_obj_get(fx, "free_only") && json_obj_get(fx, "free_only")->type == JSON_BOOL && json_obj_get(fx, "free_only")->bool_val ? 1 : 0,
            (json_obj_get(fx, "cfg_model") && json_obj_get(fx, "cfg_model")->type == JSON_STRING ? json_obj_get(fx, "cfg_model")->str_val : NULL), (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL),
            json_obj_get(fx, "pool") && json_obj_get(fx, "pool")->type == JSON_BOOL && json_obj_get(fx, "pool")->bool_val ? 1 : 0,
            json_obj_get(fx, "entry") && json_obj_get(fx, "entry")->type != JSON_NULL ? 1 : 0,
            json_obj_get(fx, "entry_key") && json_obj_get(fx, "entry_key")->type == JSON_BOOL && json_obj_get(fx, "entry_key")->bool_val ? 1 : 0,
            json_obj_get(fx, "scoped") && json_obj_get(fx, "scoped")->type == JSON_BOOL && json_obj_get(fx, "scoped")->bool_val ? 1 : 0);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_describe_openrouter_unavailable");
    }
    return 0;
}
