/* gate: _current_aux_stream_deadline */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double auxc_current_aux_stream_deadline_core(int has_value, int is_callable, double value, double callable_result);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_current_aux_stream_deadline");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *hv = fx ? json_obj_get(fx, "has") : NULL;
        json_t *cv = fx ? json_obj_get(fx, "callable") : NULL;
        json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "result") : NULL;
        double r = auxc_current_aux_stream_deadline_core(
            hv && hv->type == JSON_BOOL && hv->bool_val ? 1 : 0,
            cv && cv->type == JSON_BOOL && cv->bool_val ? 1 : 0,
            vv && vv->type == JSON_NUMBER ? vv->num_val : 0.0,
            rv && rv->type == JSON_NUMBER ? rv->num_val : 0.0);
        char pack[128];
        if (r < 0) snprintf(pack, sizeof(pack), "none"); else snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_current_aux_stream_deadline");
    }
    return 0;
}
