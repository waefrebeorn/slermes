/* gate: _notify_aux_timing_response */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_tick_hook_core(int has_hook, int raises);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_notify_aux_timing_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_tick_hook_core((json_obj_get(fx, "install") && json_obj_get(fx, "install")->type == JSON_BOOL && json_obj_get(fx, "install")->bool_val ? 1 : 0), (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_notify_aux_timing_response");
    }
    return 0;
}
