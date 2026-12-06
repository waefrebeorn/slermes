/* gate: _is_recoverable_error_job */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_pure_is_recoverable_error_job(const json_t *job);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_recoverable_error_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *job = fx ? json_obj_get(fx, "job") : NULL;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", job ? (cronjobs_pure_is_recoverable_error_job(job) ? 1 : 0) : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_recoverable_error_job");
    }
    return 0;
}
