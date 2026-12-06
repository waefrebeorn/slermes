/* gate: effective_job_state -- JSON job fixture -> pack result */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_effective_job_state(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("effective_job_state");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        char pack[8192];
        char *r = cronjobs_effective_job_state(job);
        snprintf(pack, sizeof(pack), "%s", r ? r : "NULL");
        free(r);
        WCUP_VALSTR(pack);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("effective_job_state");
    }
    return 0;
}
