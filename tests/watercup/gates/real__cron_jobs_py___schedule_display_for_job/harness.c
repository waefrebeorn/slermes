/* gate: _schedule_display_for_job -- JSON job fixture -> pack result */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_schedule_display_for_job(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_schedule_display_for_job");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        char pack[8192];
        char *r = cronjobs_schedule_display_for_job(job);
        snprintf(pack, sizeof(pack), "%s", r ? r : "NULL");
        free(r);
        WCUP_VALSTR(pack);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_schedule_display_for_job");
    }
    return 0;
}
