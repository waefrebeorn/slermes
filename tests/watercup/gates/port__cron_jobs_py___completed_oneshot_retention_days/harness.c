/* gate: _completed_oneshot_retention_days
 * Core over a cfg JSON param: fixtures are CFG_JSON or "null". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern double completed_oneshot_retention_days_core(const json_t *cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_completed_oneshot_retention_days");
        char *err = NULL;
        json_t *cfg = json_parse(argv[i], &err);
        double r = completed_oneshot_retention_days_core(cfg);
        char pack[64];
        snprintf(pack, sizeof(pack), "%.17g", r);
        WCUP_VALSTR(pack);
        if (cfg) json_free(cfg);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_completed_oneshot_retention_days");
    }
    return 0;
}
