/* gate: _create_agent */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_create_agent");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s|%s|%lld|%s|%s", (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL) ? (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL) : "", (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL) ? (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL) : "", (long long)(json_obj_get(fx, "max_iterations") && json_obj_get(fx, "max_iterations")->type == JSON_NUMBER ? json_obj_get(fx, "max_iterations")->num_val : 0.0), (json_obj_get(fx, "toolsets_pack") && json_obj_get(fx, "toolsets_pack")->type == JSON_STRING ? json_obj_get(fx, "toolsets_pack")->str_val : NULL) ? (json_obj_get(fx, "toolsets_pack") && json_obj_get(fx, "toolsets_pack")->type == JSON_STRING ? json_obj_get(fx, "toolsets_pack")->str_val : NULL) : "", (json_obj_get(fx, "route_source") && json_obj_get(fx, "route_source")->type == JSON_STRING ? json_obj_get(fx, "route_source")->str_val : NULL) ? (json_obj_get(fx, "route_source") && json_obj_get(fx, "route_source")->type == JSON_STRING ? json_obj_get(fx, "route_source")->str_val : NULL) : "global");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_create_agent");
    }
    return 0;
}
