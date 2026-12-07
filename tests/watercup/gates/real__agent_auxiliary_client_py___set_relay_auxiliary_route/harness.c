/* gate: _set_relay_auxiliary_route */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_relay_set_route_core(json_t *context, const char *provider, const char *model, const char *api_mode);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_set_relay_auxiliary_route");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_relay_set_route_core(json_obj_get(fx, "context"), (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL), (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL), (json_obj_get(fx, "api_mode") && json_obj_get(fx, "api_mode")->type == JSON_STRING ? json_obj_get(fx, "api_mode")->str_val : NULL));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_set_relay_auxiliary_route");
    }
    return 0;
}
