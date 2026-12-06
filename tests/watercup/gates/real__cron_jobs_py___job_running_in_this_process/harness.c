/* gate: _job_running_in_this_process core -- {"id":..,"running":[..]} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_job_running_in_this_process_core(const char *job_id, const json_t *running_ids);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_job_running_in_this_process");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *running = fx ? json_obj_get(fx, "running") : NULL;
        int r = (idv && idv->type == JSON_STRING)
            ? cronjobs_job_running_in_this_process_core(idv->str_val, running) : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_job_running_in_this_process");
    }
    return 0;
}
