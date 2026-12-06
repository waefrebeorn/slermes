/* gate: _get_task_extra_body */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_get_task_extra_body_core(const json_t *task_cfg, const char *task);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_task_extra_body");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "cfg") : NULL;
        char *rr = auxc_get_task_extra_body_core(tv, (json_obj_get(fx, "t") && json_obj_get(fx, "t")->type == JSON_STRING ? json_obj_get(fx, "t")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_task_extra_body");
    }
    return 0;
}
