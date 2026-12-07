/* gate: _coerce_threshold_tokens_cap */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern long long gw_ctx_coerce_max_core(int kind, double num_val, const char *str_val);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_threshold_tokens_cap");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long v = gw_ctx_coerce_max_core((json_obj_get(fx, "value") ? (json_obj_get(fx, "value")->type == JSON_BOOL ? 2 : json_obj_get(fx, "value")->type == JSON_NULL ? 3 : json_obj_get(fx, "value")->type == JSON_STRING ? 1 : json_obj_get(fx, "value")->type == JSON_NUMBER ? 0 : 3) : 3), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_BOOL ? (json_obj_get(fx, "value")->bool_val ? 1.0 : 0.0) : (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? json_obj_get(fx, "value")->num_val : 0.0)), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL));
            if (v < 0) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "%lld", v);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_threshold_tokens_cap");
    }
    return 0;
}
