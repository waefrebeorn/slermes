/* gate: _cron_next_run_matches_expr -- fixtures "SCHED|ISO" pack 0/1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_cron_next_run_matches_expr(const json_t *schedule, const char *next_run_iso);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cron_next_run_matches_expr");
        const char *fix = argv[i];
        const char *bar = strrchr(fix, '|');
        char *err = NULL;
        json_t *sched = NULL;
        if (bar) {
            char *ss = strndup(fix, (size_t)(bar - fix));
            sched = json_parse(ss, &err);
            free(ss);
        }
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", sched ? (cronjobs_cron_next_run_matches_expr(sched, bar + 1) ? 1 : 0) : -1);
        WCUP_VALSTR(pack);
        if (sched) json_free(sched);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cron_next_run_matches_expr");
    }
    return 0;
}
