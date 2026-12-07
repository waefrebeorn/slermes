/* gate: _normalize_vision_provider */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_normalize_vision_provider_core(const char *provider, const char *main_provider_seam, const json_t *alias_extra);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_vision_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_normalize_vision_provider_core((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "main") && json_obj_get(fx, "main")->type == JSON_STRING ? json_obj_get(fx, "main")->str_val : NULL), json_obj_get(fx, "aliases"));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_vision_provider");
    }
    return 0;
}
