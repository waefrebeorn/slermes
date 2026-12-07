/* gate: _room_grant_claims */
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
        WCUP_BEGIN("_room_grant_claims");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "permission") && json_obj_get(fx, "permission")->type == JSON_STRING ? json_obj_get(fx, "permission")->str_val : NULL) ? (json_obj_get(fx, "permission") && json_obj_get(fx, "permission")->type == JSON_STRING ? json_obj_get(fx, "permission")->str_val : NULL) : "", (json_obj_get(fx, "claims_pack") && json_obj_get(fx, "claims_pack")->type == JSON_STRING ? json_obj_get(fx, "claims_pack")->str_val : NULL) ? (json_obj_get(fx, "claims_pack") && json_obj_get(fx, "claims_pack")->type == JSON_STRING ? json_obj_get(fx, "claims_pack")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_room_grant_claims");
    }
    return 0;
}
