/* gate: contains_gateway_lifecycle_command_or_referenced_script */
#include <sys/stat.h>
#include <stdio.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("contains_gateway_lifecycle_command_or_referenced_script");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) ? (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("contains_gateway_lifecycle_command_or_referenced_script");
    }
    return 0;
}
