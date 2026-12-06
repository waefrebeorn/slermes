/* gate: _classify_stale_cron_next_run core -- {"schedule":..,"raw":iso,"next":iso} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_classify_stale_cron_next_run_core(const json_t *schedule,
                                                      const char *raw_next_iso, const char *next_iso);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_stale_cron_next_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sched = fx ? json_obj_get(fx, "schedule") : NULL;
        json_t *raw = fx ? json_obj_get(fx, "raw") : NULL;
        json_t *nxt = fx ? json_obj_get(fx, "next") : NULL;
        int r = (sched && raw && nxt && raw->type == JSON_STRING && nxt->type == JSON_STRING)
            ? cronjobs_classify_stale_cron_next_run_core(sched, raw->str_val, nxt->str_val) : 2;
        WCUP_VALSTR(r == 0 ? "match" : (r == 1 ? "timezone_migration" : "expr_edit"));
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_stale_cron_next_run");
    }
    return 0;
}
