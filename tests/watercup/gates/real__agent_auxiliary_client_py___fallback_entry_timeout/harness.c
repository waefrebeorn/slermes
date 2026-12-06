/* gate: _fallback_entry_timeout */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double auxc_fallback_entry_timeout_core(const json_t *task_cfg, const char *fb_label);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fallback_entry_timeout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "cfg") : NULL;
        double r = auxc_fallback_entry_timeout_core(tv, (json_obj_get(fx, "label") && json_obj_get(fx, "label")->type == JSON_STRING ? json_obj_get(fx, "label")->str_val : NULL));
        char pack[128];
        if (r < 0) snprintf(pack, sizeof(pack), "none"); else snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fallback_entry_timeout");
    }
    return 0;
}
