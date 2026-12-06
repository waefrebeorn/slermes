/* gate: _normalize_job_record -- pack dump(result) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_normalize_job_record(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_job_record");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        json_t *r = job ? cronjobs_normalize_job_record(job) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (r) json_free(r);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_job_record");
    }
    return 0;
}
