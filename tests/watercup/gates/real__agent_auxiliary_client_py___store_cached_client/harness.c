/* gate: _store_cached_client */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_cache_store_core(json_t *entries, const json_t *ops);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_store_cached_client");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *entries = json_copy(json_obj_get(fx, "entries"));
        char *rr = auxc_cache_store_core(entries ? entries : json_array(), json_obj_get(fx, "ops"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_store_cached_client");
    }
    return 0;
}
