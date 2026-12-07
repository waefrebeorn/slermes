/* gate: _scoped_key_env */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_scoped_key_env_core(const char *name, const char *scoped_value, int unscoped_error, const char *env_value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_scoped_key_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_scoped_key_env_core((json_obj_get(fx, "name") && json_obj_get(fx, "name")->type == JSON_STRING ? json_obj_get(fx, "name")->str_val : NULL), (json_obj_get(fx, "scoped") && json_obj_get(fx, "scoped")->type == JSON_STRING ? json_obj_get(fx, "scoped")->str_val : NULL), json_obj_get(fx, "unscoped") && json_obj_get(fx, "unscoped")->type == JSON_BOOL && json_obj_get(fx, "unscoped")->bool_val ? 1 : 0, (json_obj_get(fx, "env") && json_obj_get(fx, "env")->type == JSON_STRING ? json_obj_get(fx, "env")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_scoped_key_env");
    }
    return 0;
}
