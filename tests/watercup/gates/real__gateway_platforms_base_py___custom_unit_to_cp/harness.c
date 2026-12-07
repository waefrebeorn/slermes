/* gate: _custom_unit_to_cp */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern long long gw_custom_unit_utf16_core(const char *s, long long budget);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_custom_unit_to_cp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        long long r = gw_custom_unit_utf16_core((json_obj_get(fx, "s") && json_obj_get(fx, "s")->type == JSON_STRING ? json_obj_get(fx, "s")->str_val : NULL), (long long)(json_obj_get(fx, "budget") && json_obj_get(fx, "budget")->type == JSON_NUMBER ? json_obj_get(fx, "budget")->num_val : 0.0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_custom_unit_to_cp");
    }
    return 0;
}
