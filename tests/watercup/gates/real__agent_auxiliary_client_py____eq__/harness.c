/* gate: __eq__ */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_discriminator_eq_core(int same_callback, int other_is_discriminator);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__eq__");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_discriminator_eq_core((json_obj_get(fx, "same") && json_obj_get(fx, "same")->type == JSON_BOOL && json_obj_get(fx, "same")->bool_val ? 1 : 0), (json_obj_get(fx, "is_disc") && json_obj_get(fx, "is_disc")->type == JSON_BOOL && json_obj_get(fx, "is_disc")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("__eq__");
    }
    return 0;
}
