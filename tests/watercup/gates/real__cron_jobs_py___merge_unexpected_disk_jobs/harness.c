/* gate: _merge_unexpected_disk_jobs -- {"disk": str|null, "jobs": [...], "removed": [...]|null} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_merge_unexpected_disk_jobs(const json_t *jobs, const json_t *removed_ids);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_merge_unexpected_disk_jobs");
        remove("cron/jobs.json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *dv = fx ? json_obj_get(fx, "disk") : NULL;
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *rem = fx ? json_obj_get(fx, "removed") : NULL;
        if (dv && dv->type == JSON_STRING) {
            FILE *f = fopen("cron/jobs.json", "wb");
            if (f) { fputs(dv->str_val ? dv->str_val : "", f); fclose(f); }
        }
        json_t *r = jobs ? cronjobs_merge_unexpected_disk_jobs(jobs, rem) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "raise:corrupt");
        free(dump);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_merge_unexpected_disk_jobs");
    }
    return 0;
}
