/* gate: _resolve_gateway_display_bool */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_display_bool_core(const char *current_platform, const json_t *platform_only_set, int has_override, int value_kind, double value_num, const char *value_str, int default_bool);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_gateway_display_bool");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        int vkind = 2;
        double vnum = 0.0;
        const char *vstr = NULL;
        if (vv) {
            if (vv->type == JSON_BOOL) { vkind = 0; vnum = vv->bool_val ? 1.0 : 0.0; }
            else if (vv->type == JSON_STRING) { vkind = 1; vstr = vv->str_val; }
            else if (vv->type == JSON_NUMBER) { vkind = 3; vnum = vv->num_val; }
            else if (vv->type != JSON_NULL) vkind = 3;
        }
        int r = gw_display_bool_core(
            json_obj_get(fx, "current") && json_obj_get(fx, "current")->type == JSON_STRING ? json_obj_get(fx, "current")->str_val : "",
            json_obj_get(fx, "platform_only"),
            json_obj_get(fx, "has_override") && json_obj_get(fx, "has_override")->type == JSON_BOOL && json_obj_get(fx, "has_override")->bool_val ? 1 : 0,
            vkind, vnum, vstr,
            json_obj_get(fx, "default") && json_obj_get(fx, "default")->type == JSON_BOOL && json_obj_get(fx, "default")->bool_val ? 1 : 0);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_gateway_display_bool");
    }
    return 0;
}
