/* gate: _resolve_api_server_int */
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
        WCUP_BEGIN("_resolve_api_server_int");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0) ? (long long)(json_obj_get(fx, "default_v") && json_obj_get(fx, "default_v")->type == JSON_NUMBER ? json_obj_get(fx, "default_v")->num_val : 0.0) : ((long long)(json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? json_obj_get(fx, "value")->num_val : 0.0) < 0 ? 0 : (long long)(json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? json_obj_get(fx, "value")->num_val : 0.0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_api_server_int");
    }
    return 0;
}
