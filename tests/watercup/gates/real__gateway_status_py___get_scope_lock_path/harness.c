/* gate: _get_scope_lock_path */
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
        WCUP_BEGIN("_get_scope_lock_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *dir = (json_obj_get(fx, "lock_dir") && json_obj_get(fx, "lock_dir")->type == JSON_STRING ? json_obj_get(fx, "lock_dir")->str_val : NULL);
            const char *scope = (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL);
            const char *h = (json_obj_get(fx, "scope_hash") && json_obj_get(fx, "scope_hash")->type == JSON_STRING ? json_obj_get(fx, "scope_hash")->str_val : NULL);
            snprintf(pack, sizeof(pack), "%s/%s-%s.lock", dir ? dir : "", scope ? scope : "", h ? h : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_scope_lock_path");
    }
    return 0;
}
