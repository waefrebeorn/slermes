/* gate: _runtime_main_value */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_runtime_main_value_core(const json_t *runtime, const char *field);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_runtime_main_value");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_runtime_main_value_core(fx, (json_obj_get(fx, "field") && json_obj_get(fx, "field")->type == JSON_STRING ? json_obj_get(fx, "field")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_main_value");
    }
    return 0;
}
