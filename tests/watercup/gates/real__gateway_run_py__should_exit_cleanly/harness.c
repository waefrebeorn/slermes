/* gate: should_exit_cleanly */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_approval_outcome_core(int kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("should_exit_cleanly");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_BOOL && json_obj_get(fx, "value")->bool_val ? 1 : 0);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("should_exit_cleanly");
    }
    return 0;
}
