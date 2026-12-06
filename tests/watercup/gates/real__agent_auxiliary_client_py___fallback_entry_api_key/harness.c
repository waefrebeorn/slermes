/* gate: _fallback_entry_api_key */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_fallback_entry_api_key_core(const json_t *entry, const char *secret_value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fallback_entry_api_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_fallback_entry_api_key_core(json_obj_get(fx, "entry"), (json_obj_get(fx, "secret") && json_obj_get(fx, "secret")->type == JSON_STRING ? json_obj_get(fx, "secret")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fallback_entry_api_key");
    }
    return 0;
}
