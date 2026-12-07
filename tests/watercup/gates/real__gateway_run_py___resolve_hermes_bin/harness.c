/* gate: _resolve_hermes_bin */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_resolve_hermes_bin_core(int spec_present, const char *exe, int which_present, const char *which_str, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_hermes_bin");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rb[1024];
        gw_resolve_hermes_bin_core((json_obj_get(fx, "spec") && json_obj_get(fx, "spec")->type == JSON_BOOL && json_obj_get(fx, "spec")->bool_val ? 1 : 0), (json_obj_get(fx, "exe") && json_obj_get(fx, "exe")->type == JSON_STRING ? json_obj_get(fx, "exe")->str_val : NULL), (json_obj_get(fx, "which") && json_obj_get(fx, "which")->type == JSON_BOOL && json_obj_get(fx, "which")->bool_val ? 1 : 0), (json_obj_get(fx, "which_str") && json_obj_get(fx, "which_str")->type == JSON_STRING ? json_obj_get(fx, "which_str")->str_val : NULL), rb, sizeof(rb));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rb);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_hermes_bin");
    }
    return 0;
}
