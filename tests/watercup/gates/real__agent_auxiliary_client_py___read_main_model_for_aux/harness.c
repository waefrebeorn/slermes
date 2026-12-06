/* gate: _read_main_model_for_aux */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_read_main_model_for_aux_core(const char *model, const char *provider, const char *agg_model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_main_model_for_aux");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_read_main_model_for_aux_core((json_obj_get(fx, "m") && json_obj_get(fx, "m")->type == JSON_STRING ? json_obj_get(fx, "m")->str_val : NULL), (json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "agg") && json_obj_get(fx, "agg")->type == JSON_STRING ? json_obj_get(fx, "agg")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_main_model_for_aux");
    }
    return 0;
}
