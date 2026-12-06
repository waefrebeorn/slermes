/* gate: is_job_runnable -- fixtures JOB_JSON pack 1/0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_is_job_runnable(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_job_runnable");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        int r = (job && cronjobs_is_job_runnable(job)) ? 1 : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_job_runnable");
    }
    return 0;
}
