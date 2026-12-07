/* gate: _recoverable_pool_provider */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_recoverable_pool_provider_core(const char *resolved_provider, const char *client_base, const char *client_key, const json_t *main_runtime, int same_path, const char *known_provider_seam, const char *registry_provider_seam, const char *registry_base_seam);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_recoverable_pool_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_recoverable_pool_provider_core((json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL), (json_obj_get(fx, "client_base") && json_obj_get(fx, "client_base")->type == JSON_STRING ? json_obj_get(fx, "client_base")->str_val : NULL), (json_obj_get(fx, "client_key") && json_obj_get(fx, "client_key")->type == JSON_STRING ? json_obj_get(fx, "client_key")->str_val : NULL), json_obj_get(fx, "runtime"), json_obj_get(fx, "same_path") && json_obj_get(fx, "same_path")->type == JSON_BOOL && json_obj_get(fx, "same_path")->bool_val ? 1 : 0, (json_obj_get(fx, "known") && json_obj_get(fx, "known")->type == JSON_STRING ? json_obj_get(fx, "known")->str_val : NULL), (json_obj_get(fx, "reg_provider") && json_obj_get(fx, "reg_provider")->type == JSON_STRING ? json_obj_get(fx, "reg_provider")->str_val : NULL), (json_obj_get(fx, "reg_base") && json_obj_get(fx, "reg_base")->type == JSON_STRING ? json_obj_get(fx, "reg_base")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_recoverable_pool_provider");
    }
    return 0;
}
