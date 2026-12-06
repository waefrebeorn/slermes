/* gate: _task_prefers_fast_model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int aux_task_prefers_fast_model(const char *task, const json_t *task_config);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_task_prefers_fast_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "cfg") : NULL;
        int r = aux_task_prefers_fast_model((json_obj_get(fx, "t") && json_obj_get(fx, "t")->type == JSON_STRING ? json_obj_get(fx, "t")->str_val : NULL), tv);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_task_prefers_fast_model");
    }
    return 0;
}
