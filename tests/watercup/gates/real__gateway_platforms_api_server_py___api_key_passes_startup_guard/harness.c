/* gate: _api_key_passes_startup_guard */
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
        WCUP_BEGIN("_api_key_passes_startup_guard");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", ((json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL) && *(json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL) && (json_obj_get(fx, "usable") && json_obj_get(fx, "usable")->type == JSON_BOOL && json_obj_get(fx, "usable")->bool_val ? 1 : 0)) ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_api_key_passes_startup_guard");
    }
    return 0;
}
