/* gate: _cron_next_run_matches_expr -- {"schedule":..,"at":iso} pack 1/0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_cron_next_run_matches_expr(const json_t *schedule, const char *next_run_iso);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cron_next_run_matches_expr");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sched = fx ? json_obj_get(fx, "schedule") : NULL;
        json_t *at = fx ? json_obj_get(fx, "at") : NULL;
        int r = (sched && at && at->type == JSON_STRING)
            ? (cronjobs_cron_next_run_matches_expr(sched, at->str_val) ? 1 : 0) : 1;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cron_next_run_matches_expr");
    }
    return 0;
}
