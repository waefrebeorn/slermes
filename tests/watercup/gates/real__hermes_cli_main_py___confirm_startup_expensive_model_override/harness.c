/* gate: _confirm_startup_expensive_model_override */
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
        WCUP_BEGIN("_confirm_startup_expensive_model_override");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *m = (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL);
            const char *p = (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL);
            if ((!m || !*m) && (!p || !*p)) snprintf(pack, sizeof(pack), "ok|skip");
            else snprintf(pack, sizeof(pack), "ok|checked:%lld", (long long)(json_obj_get(fx, "warnings_count") && json_obj_get(fx, "warnings_count")->type == JSON_NUMBER ? json_obj_get(fx, "warnings_count")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_confirm_startup_expensive_model_override");
    }
    return 0;
}
