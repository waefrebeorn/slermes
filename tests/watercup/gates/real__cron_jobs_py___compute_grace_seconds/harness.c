/* gate: _compute_grace_seconds core -- {"schedule":..,"grace":..} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_compute_grace_seconds_core(const json_t *schedule, const json_t *grace_minutes);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_grace_seconds");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sched = fx ? json_obj_get(fx, "schedule") : NULL;
        json_t *grace = fx ? json_obj_get(fx, "grace") : NULL;
        int r = cronjobs_compute_grace_seconds_core(sched, grace);
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compute_grace_seconds");
    }
    return 0;
}
