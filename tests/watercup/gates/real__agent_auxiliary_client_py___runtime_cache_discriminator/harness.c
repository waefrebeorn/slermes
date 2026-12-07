/* gate: _runtime_cache_discriminator */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_runtime_cache_discriminator_core(const char *field, const json_t *value, int is_callable);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_runtime_cache_discriminator");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_runtime_cache_discriminator_core((json_obj_get(fx, "field") && json_obj_get(fx, "field")->type == JSON_STRING ? json_obj_get(fx, "field")->str_val : NULL), json_obj_get(fx, "value"), json_obj_get(fx, "callable") && json_obj_get(fx, "callable")->type == JSON_BOOL && json_obj_get(fx, "callable")->bool_val ? 1 : 0);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_cache_discriminator");
    }
    return 0;
}
