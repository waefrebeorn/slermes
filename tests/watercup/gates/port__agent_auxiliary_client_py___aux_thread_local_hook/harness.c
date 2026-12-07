/* gate: _aux_thread_local_hook -- install/restore sequence */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_thread_local_hook_core(int prev_present, int new_callable, int new_present);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_thread_local_hook");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int pp = (fx && json_obj_get(fx, "prev_present") && json_obj_get(fx, "prev_present")->type == JSON_BOOL && json_obj_get(fx, "prev_present")->bool_val) ? 1 : 0;
        int nc = (fx && json_obj_get(fx, "new_callable") && json_obj_get(fx, "new_callable")->type == JSON_BOOL && json_obj_get(fx, "new_callable")->bool_val) ? 1 : 0;
        int np = (fx && json_obj_get(fx, "new_present") && json_obj_get(fx, "new_present")->type == JSON_BOOL && json_obj_get(fx, "new_present")->bool_val) ? 1 : 0;
        char *rr = auxc_thread_local_hook_core(pp, nc, np);
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_thread_local_hook");
    }
    return 0;
}
