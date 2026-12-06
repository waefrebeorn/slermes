/* gate: _compression_fast_lane_controls */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_compression_fast_lane_controls_core(const char *task, const json_t *max_tokens_node, const json_t *extra_body_node, const char *actual_provider, const char *actual_model, const char *requested_provider, const char *requested_model, const json_t *route_config, const json_t *leak_guard_config);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compression_fast_lane_controls");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_compression_fast_lane_controls_core((json_obj_get(fx, "task") && json_obj_get(fx, "task")->type == JSON_STRING ? json_obj_get(fx, "task")->str_val : NULL), json_obj_get(fx, "max_tokens"), json_obj_get(fx, "extra_body"), (json_obj_get(fx, "actual_provider") && json_obj_get(fx, "actual_provider")->type == JSON_STRING ? json_obj_get(fx, "actual_provider")->str_val : NULL), (json_obj_get(fx, "actual_model") && json_obj_get(fx, "actual_model")->type == JSON_STRING ? json_obj_get(fx, "actual_model")->str_val : NULL), (json_obj_get(fx, "requested_provider") && json_obj_get(fx, "requested_provider")->type == JSON_STRING ? json_obj_get(fx, "requested_provider")->str_val : NULL), (json_obj_get(fx, "requested_model") && json_obj_get(fx, "requested_model")->type == JSON_STRING ? json_obj_get(fx, "requested_model")->str_val : NULL), json_obj_get(fx, "route_config"), json_obj_get(fx, "leak_guard"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compression_fast_lane_controls");
    }
    return 0;
}
