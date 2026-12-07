/* gate: _cache_session_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_source_core(const json_t *entries, const char *key, long long max_size, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cache_session_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cs[4096];
        json_t *mv = fx ? json_obj_get(fx, "max") : NULL;
        gw_cache_source_core(json_obj_get(fx, "entries"), (json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL),
            mv && mv->type == JSON_NUMBER ? (long long)mv->num_val : 512, cs, sizeof(cs));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", cs);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cache_session_source");
    }
    return 0;
}
