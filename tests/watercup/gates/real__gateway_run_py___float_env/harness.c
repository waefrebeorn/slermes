/* gate: _float_env */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double gw_float_env(const char *name, double default_val);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_float_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "set") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "raw") : NULL;
        json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
        if (sv && sv->type == JSON_BOOL && sv->bool_val)
            setenv("WC_FLOAT_ENV_X", rv && rv->type == JSON_STRING ? rv->str_val : "", 1);
        else
            unsetenv("WC_FLOAT_ENV_X");
        double r = gw_float_env("WC_FLOAT_ENV_X", dv && dv->type == JSON_NUMBER ? dv->num_val : 0.0);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_float_env");
    }
    return 0;
}
