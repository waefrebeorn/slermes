/* gate: _resolve_gateway_model_context */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_model_context_core(const char *resolved_model, const char *provider, const char *base_url, int has_pin, long long detected_len, int fell_through, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_gateway_model_context");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mc[1024];
        gw_model_context_core((json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL), (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL), (json_obj_get(fx, "base_url") && json_obj_get(fx, "base_url")->type == JSON_STRING ? json_obj_get(fx, "base_url")->str_val : NULL),
            json_obj_get(fx, "has_pin") && json_obj_get(fx, "has_pin")->type == JSON_BOOL && json_obj_get(fx, "has_pin")->bool_val ? 1 : 0,
            json_obj_get(fx, "detected") && json_obj_get(fx, "detected")->type == JSON_NUMBER ? (long long)json_obj_get(fx, "detected")->num_val : 0,
            json_obj_get(fx, "fell") && json_obj_get(fx, "fell")->type == JSON_BOOL && json_obj_get(fx, "fell")->bool_val ? 1 : 0,
            mc, sizeof(mc));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", mc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_gateway_model_context");
    }
    return 0;
}
