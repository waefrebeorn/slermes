/* gate: _release_platform_lock */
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
        WCUP_BEGIN("_release_platform_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL) && (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) ? (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL) : "none", (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) && (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL) ? (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) : "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_release_platform_lock");
    }
    return 0;
}
