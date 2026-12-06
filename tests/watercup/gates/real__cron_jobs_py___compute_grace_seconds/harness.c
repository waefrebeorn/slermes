/* gate: _compute_grace_seconds -- fixtures "SCHED_JSON|GRACE_JSON" */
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
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *sched = NULL, *grace = NULL;
        if (bar) {
            char *ss = strndup(fix, (size_t)(bar - fix));
            sched = json_parse(ss, &err);
            grace = json_parse(bar + 1, &err);
            free(ss);
        }
        int r = cronjobs_compute_grace_seconds_core(sched, grace);
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (sched) json_free(sched);
        if (grace) json_free(grace);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compute_grace_seconds");
    }
    return 0;
}
