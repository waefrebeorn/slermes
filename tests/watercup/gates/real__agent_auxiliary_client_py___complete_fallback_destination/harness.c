/* gate: _complete_fallback_destination core -- pack provider|base|mode|model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void auxc_complete_fallback_destination_core(const char *provider, const char *base_url, const char *api_mode, const char *model, const char *runtime_mode_seam, char *out, size_t out_sz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_complete_fallback_destination");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        json_t *av = fx ? json_obj_get(fx, "api_mode") : NULL;
        auxc_complete_fallback_destination_core((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL), av && av->type == JSON_STRING ? av->str_val : NULL, (json_obj_get(fx, "m") && json_obj_get(fx, "m")->type == JSON_STRING ? json_obj_get(fx, "m")->str_val : NULL), (json_obj_get(fx, "runtime_mode") && json_obj_get(fx, "runtime_mode")->type == JSON_STRING ? json_obj_get(fx, "runtime_mode")->str_val : NULL), pack, sizeof(pack));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_complete_fallback_destination");
    }
    return 0;
}
