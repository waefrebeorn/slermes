/* gate: _startup_restore_drain_timeout_secs */
#include <sys/stat.h>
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
        WCUP_BEGIN("_startup_restore_drain_timeout_secs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "set") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "raw") : NULL;
        if (sv && sv->type == JSON_BOOL && sv->bool_val)
            setenv("HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT", rv && rv->type == JSON_STRING ? rv->str_val : "", 1);
        else
            unsetenv("HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT");
        double r = gw_float_env("HERMES_STARTUP_RESTORE_DRAIN_TIMEOUT", 30.0);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_startup_restore_drain_timeout_secs");
    }
    return 0;
}
