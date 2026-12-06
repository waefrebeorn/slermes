/* gate: job_payload_is_empty -- JSON job fixture -> pack result */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_job_payload_is_empty(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("job_payload_is_empty");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        char pack[8192];
        snprintf(pack, sizeof(pack), "%d", cronjobs_job_payload_is_empty(job) ? 1 : 0);
        WCUP_VALSTR(pack);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("job_payload_is_empty");
    }
    return 0;
}
