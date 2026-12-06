/* gate: _is_recoverable_error_job -- JSON job fixture -> pack result */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_pure_is_recoverable_error_job(const json_t *job);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_recoverable_error_job");
        char *err = NULL;
        json_t *job = json_parse(argv[i], &err);
        json_t *res = NULL;
        char pack[4096];
        snprintf(pack, sizeof(pack), "%d", cronjobs_pure_is_recoverable_error_job(job) ? 1 : 0);
        WCUP_VALSTR(pack);
        if (res) json_free(res);
        if (job) json_free(job);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_recoverable_error_job");
    }
    return 0;
}
