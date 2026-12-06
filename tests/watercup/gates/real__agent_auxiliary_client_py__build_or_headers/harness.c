/* gate: build_or_headers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_build_or_headers_core(const json_t *or_config, const char *env_cache, const char *env_ttl);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_or_headers");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ov = fx ? json_obj_get(fx, "or_config") : NULL;
        char *rr = auxc_build_or_headers_core(ov, (json_obj_get(fx, "env_cache") && json_obj_get(fx, "env_cache")->type == JSON_STRING ? json_obj_get(fx, "env_cache")->str_val : NULL), (json_obj_get(fx, "env_ttl") && json_obj_get(fx, "env_ttl")->type == JSON_STRING ? json_obj_get(fx, "env_ttl")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_or_headers");
    }
    return 0;
}
