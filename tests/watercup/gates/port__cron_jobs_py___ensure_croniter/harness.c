/* gate: _ensure_croniter core -- {"has":-1/0/1,"retry":secs,"import_ok":0/1,"now":secs} pack has:retry:result */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_ensure_croniter_core(int *has_state, double *retry_at,
                                         int import_ok, double now_mono);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_croniter");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *hv = fx ? json_obj_get(fx, "has") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "retry") : NULL;
        json_t *iv = fx ? json_obj_get(fx, "import_ok") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        int has = (hv && hv->type == JSON_NUMBER) ? (int)hv->num_val : -1;
        double retry = (rv && rv->type == JSON_NUMBER) ? rv->num_val : 0.0;
        int ok = cronjobs_ensure_croniter_core(&has, &retry,
            (iv && iv->type == JSON_BOOL && iv->bool_val) ? 1 : 0,
            nv ? nv->num_val : 0.0);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d:%g:%d", has, retry, ok);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_croniter");
    }
    return 0;
}
