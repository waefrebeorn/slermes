/* gate: _fallback_destination_from_entry core -- pack provider|base|mode|model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void auxc_fallback_destination_from_entry_core(const json_t *entry, const char *client_base, const char *fb_model, const char *runtime_mode_seam, char *out, size_t out_sz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fallback_destination_from_entry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        json_t *ev = fx ? json_obj_get(fx, "entry") : NULL;
        auxc_fallback_destination_from_entry_core(ev, (json_obj_get(fx, "client_base") && json_obj_get(fx, "client_base")->type == JSON_STRING ? json_obj_get(fx, "client_base")->str_val : NULL), (json_obj_get(fx, "fb_model") && json_obj_get(fx, "fb_model")->type == JSON_STRING ? json_obj_get(fx, "fb_model")->str_val : NULL), (json_obj_get(fx, "runtime_mode") && json_obj_get(fx, "runtime_mode")->type == JSON_STRING ? json_obj_get(fx, "runtime_mode")->str_val : NULL), pack, sizeof(pack));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fallback_destination_from_entry");
    }
    return 0;
}
