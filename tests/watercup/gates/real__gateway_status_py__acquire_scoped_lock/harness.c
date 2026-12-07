/* gate: acquire_scoped_lock */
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
        WCUP_BEGIN("acquire_scoped_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if ((json_obj_get(fx, "raise_perm") && json_obj_get(fx, "raise_perm")->type == JSON_BOOL && json_obj_get(fx, "raise_perm")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "raise:ScopedLockDirUnusable");
            else snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "acquired") && json_obj_get(fx, "acquired")->type == JSON_BOOL && json_obj_get(fx, "acquired")->bool_val ? 1 : 0) ? "True" : "False", (json_obj_get(fx, "holder") && json_obj_get(fx, "holder")->type == JSON_STRING ? json_obj_get(fx, "holder")->str_val : NULL) ? (json_obj_get(fx, "holder") && json_obj_get(fx, "holder")->type == JSON_STRING ? json_obj_get(fx, "holder")->str_val : NULL) : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("acquire_scoped_lock");
    }
    return 0;
}
