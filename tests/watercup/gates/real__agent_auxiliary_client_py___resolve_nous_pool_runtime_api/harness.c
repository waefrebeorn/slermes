/* gate: _resolve_nous_pool_runtime_api */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_resolve_nous_pool_runtime_api_core(int has_pool, int has_creds, const json_t *entry_state, int agent_key_usable, const json_t *refreshed_state, int force_refresh);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_nous_pool_runtime_api");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_resolve_nous_pool_runtime_api_core(
            json_obj_get(fx, "has_pool") && json_obj_get(fx, "has_pool")->type == JSON_BOOL && json_obj_get(fx, "has_pool")->bool_val ? 1 : 0,
            json_obj_get(fx, "has_creds") && json_obj_get(fx, "has_creds")->type == JSON_BOOL && json_obj_get(fx, "has_creds")->bool_val ? 1 : 0,
            json_obj_get(fx, "entry"),
            json_obj_get(fx, "agent_usable") && json_obj_get(fx, "agent_usable")->type == JSON_BOOL && json_obj_get(fx, "agent_usable")->bool_val ? 1 : 0,
            json_obj_get(fx, "refreshed"),
            json_obj_get(fx, "force") && json_obj_get(fx, "force")->type == JSON_BOOL && json_obj_get(fx, "force")->bool_val ? 1 : 0);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_nous_pool_runtime_api");
    }
    return 0;
}
