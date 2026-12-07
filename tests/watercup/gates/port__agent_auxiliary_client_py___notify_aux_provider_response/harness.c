/* gate: _notify_aux_provider_response -- timing tick then progress tick */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_tick_hook_core(int has_hook, int raises);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_notify_aux_provider_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int ti = (fx && json_obj_get(fx, "timing_install") && json_obj_get(fx, "timing_install")->type == JSON_BOOL && json_obj_get(fx, "timing_install")->bool_val) ? 1 : 0;
        int tr = (fx && json_obj_get(fx, "timing_raises") && json_obj_get(fx, "timing_raises")->type == JSON_BOOL && json_obj_get(fx, "timing_raises")->bool_val) ? 1 : 0;
        int pi = (fx && json_obj_get(fx, "progress_install") && json_obj_get(fx, "progress_install")->type == JSON_BOOL && json_obj_get(fx, "progress_install")->bool_val) ? 1 : 0;
        int pr = (fx && json_obj_get(fx, "progress_raises") && json_obj_get(fx, "progress_raises")->type == JSON_BOOL && json_obj_get(fx, "progress_raises")->bool_val) ? 1 : 0;
        char *r1 = auxc_tick_hook_core(ti, tr);
        char *r2 = auxc_tick_hook_core(pi, pr);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s,%s", r1 ? r1 : "null", r2 ? r2 : "null");
        WCUP_VALSTR(pack);
        free(r1); free(r2);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_notify_aux_provider_response");
    }
    return 0;
}
