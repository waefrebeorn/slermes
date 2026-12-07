/* gate: _maybe_wrap_anthropic */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_maybe_wrap_anthropic_core(int is_stub, int is_specialized, int declares_skip, const char *api_mode, int speaks_anthropic, int sdk_present);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_maybe_wrap_anthropic");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_maybe_wrap_anthropic_core(
            json_obj_get(fx, "is_stub") && json_obj_get(fx, "is_stub")->type == JSON_BOOL && json_obj_get(fx, "is_stub")->bool_val ? 1 : 0,
            json_obj_get(fx, "is_special") && json_obj_get(fx, "is_special")->type == JSON_BOOL && json_obj_get(fx, "is_special")->bool_val ? 1 : 0,
            json_obj_get(fx, "declares") && json_obj_get(fx, "declares")->type == JSON_BOOL && json_obj_get(fx, "declares")->bool_val ? 1 : 0,
            (json_obj_get(fx, "api_mode") && json_obj_get(fx, "api_mode")->type == JSON_STRING ? json_obj_get(fx, "api_mode")->str_val : NULL),
            json_obj_get(fx, "speaks") && json_obj_get(fx, "speaks")->type == JSON_BOOL && json_obj_get(fx, "speaks")->bool_val ? 1 : 0,
            json_obj_get(fx, "sdk") && json_obj_get(fx, "sdk")->type == JSON_BOOL && json_obj_get(fx, "sdk")->bool_val ? 1 : 0);
        char pack[16];
        snprintf(pack, sizeof(pack), "%s", r ? "wrap" : "same");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_maybe_wrap_anthropic");
    }
    return 0;
}
