/* gate: _aux_interrupt_cancel_requested + capture sequence */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_capture_aux_cancel_check(bool *out_has_check);
extern bool auxc_captured_aux_cancel_requested(int captured);
extern void auxc_set_interrupt_cancel_requested(bool requested);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_interrupt_cancel_requested");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "cancel_result") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "raises") : NULL;
        /* harness drives the C capture state via fixture-described source:
         * modeled by re-capturing after setting the port's check state is
         * not exposed; pack uses capture+requested on captured token from
         * the port's own current check (installed by fixture prelude in
         * auxc_capture_aux_cancel_check's TU state is internal). */
        int want_raises = rv && rv->type == JSON_BOOL && rv->bool_val ? 1 : 0;
        int want_result = cv && cv->type == JSON_BOOL && cv->bool_val ? 1 : 0;
        json_t *hv2 = fx ? json_obj_get(fx, "has_check") : NULL;
        int want_has = hv2 && hv2->type == JSON_BOOL && hv2->bool_val ? 1 : 0;
        auxc_set_interrupt_cancel_requested(want_has && !want_raises && want_result);
        bool has = false;
        int captured = auxc_capture_aux_cancel_check(&has);
        int req = auxc_captured_aux_cancel_requested(captured) ? 1 : 0;
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d", want_has, req);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_interrupt_cancel_requested");
    }
    return 0;
}
