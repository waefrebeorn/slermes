/* gate: _effective_provider_for_client */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_effective_provider_for_client_core(const json_t *client_attrs, const char *fallback);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_effective_provider_for_client");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_effective_provider_for_client_core(json_obj_get(fx, "client"), (json_obj_get(fx, "fallback") && json_obj_get(fx, "fallback")->type == JSON_STRING ? json_obj_get(fx, "fallback")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_effective_provider_for_client");
    }
    return 0;
}
