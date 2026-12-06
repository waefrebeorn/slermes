/* gate: fire_claim_fence -- {"jobs":..,"id":..,"owner":..} pack 0/1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool cron_jobs_fire_claim_fence(const char *job_id, const char *expected_owner);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fire_claim_fence");
        remove("cron/jobs.json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        if (jobs) {
            json_t *doc = json_object();
            json_set(doc, "jobs", json_copy(jobs));
            char *ser = json_dumps_default(doc);
            json_free(doc);
            FILE *f = fopen("cron/jobs.json", "wb");
            if (f) { fputs(ser ? ser : "", f); fclose(f); }
            free(ser);
        }
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "owner") : NULL;
        int r = (idv && ov) ? (cron_jobs_fire_claim_fence(idv->str_val, ov->str_val) ? 1 : 0) : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("fire_claim_fence");
    }
    return 0;
}
