/* gate: _effective_aux_timeout */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double auxc_effective_aux_timeout_core(const char *task, const json_t *explicit_timeout, const json_t *task_cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_effective_aux_timeout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "task_cfg") : NULL;
        double r = auxc_effective_aux_timeout_core((json_obj_get(fx, "task") && json_obj_get(fx, "task")->type == JSON_STRING ? json_obj_get(fx, "task")->str_val : NULL), json_obj_get(fx, "explicit"), tv);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_effective_aux_timeout");
    }
    return 0;
}
