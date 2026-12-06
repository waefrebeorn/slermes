/* gate: _model_recency_key */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void auxc_model_recency_key_core(const char *model_id, char *out, size_t out_sz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_recency_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048]; auxc_model_recency_key_core((json_obj_get(fx, "m") && json_obj_get(fx, "m")->type == JSON_STRING ? json_obj_get(fx, "m")->str_val : NULL), pack, sizeof(pack));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_model_recency_key");
    }
    return 0;
}
