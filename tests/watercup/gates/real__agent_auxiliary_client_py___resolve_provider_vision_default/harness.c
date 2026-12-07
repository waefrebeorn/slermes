/* gate: _resolve_provider_vision_default */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_provider_vision_default_core(const char *provider, const char *profile_vision);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_provider_vision_default");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_resolve_provider_vision_default_core((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_provider_vision_default");
    }
    return 0;
}
