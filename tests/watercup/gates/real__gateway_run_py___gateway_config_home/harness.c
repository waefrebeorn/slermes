/* gate: _gateway_config_home */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_config_home_core(int has_override, const char *override_str, const char *home_str, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_config_home");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char gh[1024];
        gw_config_home_core((json_obj_get(fx, "has_override") && json_obj_get(fx, "has_override")->type == JSON_BOOL && json_obj_get(fx, "has_override")->bool_val ? 1 : 0), (json_obj_get(fx, "override") && json_obj_get(fx, "override")->type == JSON_STRING ? json_obj_get(fx, "override")->str_val : NULL), (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL), gh, sizeof(gh));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", gh);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_config_home");
    }
    return 0;
}
