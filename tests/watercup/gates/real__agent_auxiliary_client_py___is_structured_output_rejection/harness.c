/* gate: _is_structured_output_rejection core -- {"m":..,"status":..} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool auxc_is_structured_output_rejection_core(const char *msg, long status_code);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_structured_output_rejection");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "m") : NULL;
        json_t *sv = fx ? json_obj_get(fx, "status") : NULL;
        long status = (sv && sv->type == JSON_NUMBER) ? (long)sv->num_val : -1;
        int r = auxc_is_structured_output_rejection_core(
            mv && mv->type == JSON_STRING ? mv->str_val : "", status) ? 1 : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_structured_output_rejection");
    }
    return 0;
}
