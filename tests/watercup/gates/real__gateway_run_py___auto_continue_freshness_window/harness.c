/* gate: _auto_continue_freshness_window */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_freshness_env_core(int has_raw, const char *raw, double *out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_auto_continue_freshness_window");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "set") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "raw") : NULL;
        double outv = 0.0;
        gw_freshness_env_core(sv && sv->type == JSON_BOOL && sv->bool_val ? 1 : 0,
                              rv && rv->type == JSON_STRING ? rv->str_val : NULL, &outv);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", outv);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_auto_continue_freshness_window");
    }
    return 0;
}
