/* gate: _get_task_max_concurrency */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_get_task_max_concurrency(const char *task, const char *config_json);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_task_max_concurrency");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "cfg") : NULL;
        char *cfgstr = tv ? json_dumps_default(tv) : NULL;
        int r = auxc_get_task_max_concurrency((json_obj_get(fx, "t") && json_obj_get(fx, "t")->type == JSON_STRING ? json_obj_get(fx, "t")->str_val : NULL), cfgstr);
        char pack[64];
        if (r < 0) snprintf(pack, sizeof(pack), "none"); else snprintf(pack, sizeof(pack), "%d", r);
        free(cfgstr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_task_max_concurrency");
    }
    return 0;
}
