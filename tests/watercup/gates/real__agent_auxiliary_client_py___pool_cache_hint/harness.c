/* gate: _pool_cache_hint */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_pool_cache_hint_core(const char *provider, const char *main_provider_seam, const json_t *runtime_node, const char *entry_id, int digest_present);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_pool_cache_hint");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_pool_cache_hint_core((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "main_provider") && json_obj_get(fx, "main_provider")->type == JSON_STRING ? json_obj_get(fx, "main_provider")->str_val : NULL), json_obj_get(fx, "runtime"), ((json_obj_get(fx, "entry") && json_obj_get(fx, "entry")->type == JSON_OBJECT && json_obj_get(json_obj_get(fx, "entry"), "id") && json_obj_get(json_obj_get(fx, "entry"), "id")->type == JSON_STRING ? json_obj_get(json_obj_get(fx, "entry"), "id")->str_val : NULL) && json_obj_get(fx, "entry_id")->type == JSON_STRING ? json_obj_get(fx, "entry_id")->str_val : NULL), json_obj_get(fx, "digest_present") && json_obj_get(fx, "digest_present")->type == JSON_BOOL && json_obj_get(fx, "digest_present")->bool_val ? 1 : 0);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pool_cache_hint");
    }
    return 0;
}
