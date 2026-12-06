/* gate: _fixed_temperature_for_model -- {"m":..} pack omit/0.5/none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int auxc_fixed_temperature_for_model(const char *model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fixed_temperature_for_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "m") : NULL;
        int r = auxc_fixed_temperature_for_model(
            mv && mv->type == JSON_STRING ? mv->str_val : NULL);
        WCUP_VALSTR(r < 0 ? "omit" : (r == 5 ? "0.5" : "none"));
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fixed_temperature_for_model");
    }
    return 0;
}
