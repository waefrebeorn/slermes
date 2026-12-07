/* gate: _pool_runtime_base_url */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_pool_runtime_base_url_core(const json_t *entry, const char *fallback, const char *nous_env_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_pool_runtime_base_url");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_pool_runtime_base_url_core(json_obj_get(fx, "entry"), (json_obj_get(fx, "fallback") && json_obj_get(fx, "fallback")->type == JSON_STRING ? json_obj_get(fx, "fallback")->str_val : NULL), (json_obj_get(fx, "nous_env") && json_obj_get(fx, "nous_env")->type == JSON_STRING ? json_obj_get(fx, "nous_env")->str_val : NULL));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pool_runtime_base_url");
    }
    return 0;
}
