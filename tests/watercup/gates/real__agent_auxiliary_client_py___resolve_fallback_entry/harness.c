/* gate: _resolve_fallback_entry */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_fallback_entry_core(int has_provider, int has_model, int client_found);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_fallback_entry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_resolve_fallback_entry_core((json_obj_get(fx, "has_provider") && json_obj_get(fx, "has_provider")->type == JSON_BOOL && json_obj_get(fx, "has_provider")->bool_val ? 1 : 0), (json_obj_get(fx, "has_model") && json_obj_get(fx, "has_model")->type == JSON_BOOL && json_obj_get(fx, "has_model")->bool_val ? 1 : 0), (json_obj_get(fx, "found") && json_obj_get(fx, "found")->type == JSON_BOOL && json_obj_get(fx, "found")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_fallback_entry");
    }
    return 0;
}
