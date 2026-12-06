/* gate: _get_task_timeout core -- {"cfg": {..}|null, "default": secs} pack %g */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern double auxc_get_task_timeout_core(const json_t *task_cfg, double default_timeout);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_task_timeout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cfg = fx ? json_obj_get(fx, "cfg") : NULL;
        json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
        double dflt = dv && dv->type == JSON_NUMBER ? dv->num_val : 120.0;
        double r = auxc_get_task_timeout_core(cfg, dflt);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_task_timeout");
    }
    return 0;
}
