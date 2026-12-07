/* gate: load_gateway_config_for_runner */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_load_runner_core(int probe_multiplex, int scope_raises, const char *probe_tag, const char *scoped_tag, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("load_gateway_config_for_runner");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char lr[512];
        gw_load_runner_core((json_obj_get(fx, "probe_multiplex") && json_obj_get(fx, "probe_multiplex")->type == JSON_BOOL && json_obj_get(fx, "probe_multiplex")->bool_val ? 1 : 0), (json_obj_get(fx, "scope_raises") && json_obj_get(fx, "scope_raises")->type == JSON_BOOL && json_obj_get(fx, "scope_raises")->bool_val ? 1 : 0), (json_obj_get(fx, "probe_tag") && json_obj_get(fx, "probe_tag")->type == JSON_STRING ? json_obj_get(fx, "probe_tag")->str_val : NULL), (json_obj_get(fx, "scoped_tag") && json_obj_get(fx, "scoped_tag")->type == JSON_STRING ? json_obj_get(fx, "scoped_tag")->str_val : NULL), lr, sizeof(lr));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", lr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("load_gateway_config_for_runner");
    }
    return 0;
}
