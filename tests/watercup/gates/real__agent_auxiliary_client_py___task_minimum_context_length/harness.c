/* gate: _task_minimum_context_length */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern long auxc_task_minimum_context_length_core(const char *task);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_task_minimum_context_length");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        long r = auxc_task_minimum_context_length_core((json_obj_get(fx, "t") && json_obj_get(fx, "t")->type == JSON_STRING ? json_obj_get(fx, "t")->str_val : NULL));
        char pack[64];
        if (r < 0) snprintf(pack, sizeof(pack), "none"); else snprintf(pack, sizeof(pack), "%ld", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_task_minimum_context_length");
    }
    return 0;
}
