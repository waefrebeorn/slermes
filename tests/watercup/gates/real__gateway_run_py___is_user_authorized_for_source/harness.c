/* gate: _is_user_authorized_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_authz_core(int under_runs, int authorized, int delegation_off, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_user_authorized_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char az[128];
        gw_authz_core(1, (json_obj_get(fx, "authorized") && json_obj_get(fx, "authorized")->type == JSON_BOOL && json_obj_get(fx, "authorized")->bool_val ? 1 : 0), (json_obj_get(fx, "delegation_off") && json_obj_get(fx, "delegation_off")->type == JSON_BOOL && json_obj_get(fx, "delegation_off")->bool_val ? 1 : 0), az, sizeof(az));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", az);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_user_authorized_for_source");
    }
    return 0;
}
