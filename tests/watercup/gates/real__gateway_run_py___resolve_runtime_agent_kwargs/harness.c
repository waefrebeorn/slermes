/* gate: _resolve_runtime_agent_kwargs */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_runtime_kwargs_core(const json_t *runtime, int fallback_present, const char *fallback_model, const char *notice);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_runtime_agent_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_runtime_kwargs_core(json_obj_get(fx, "runtime"),
            json_obj_get(fx, "fallback") && json_obj_get(fx, "fallback")->type == JSON_OBJECT ? 1 : 0,
            json_obj_get(fx, "fallback") && json_obj_get(fx, "fallback")->type == JSON_OBJECT && json_obj_get(json_obj_get(fx, "fallback"), "model") && json_obj_get(json_obj_get(fx, "fallback"), "model")->type == JSON_STRING ? json_obj_get(json_obj_get(fx, "fallback"), "model")->str_val : NULL,
            json_obj_get(fx, "notice") && json_obj_get(fx, "notice")->type == JSON_STRING ? json_obj_get(fx, "notice")->str_val : NULL);
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_runtime_agent_kwargs");
    }
    return 0;
}
