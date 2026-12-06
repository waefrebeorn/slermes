/* gate: _record_persisted_error_recovery core -- {"state":..,"job":..,"prev":..,"_now":..,"_off":..} pack state|file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_record_persisted_error_recovery_core(json_t *state, const json_t *job,
                                                          const char *previous_next_run,
                                                          long long now_epoch, long long hermes_off,
                                                          const char *cron_dir);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_persisted_error_recovery");
        remove("cron/persisted_error_recoveries.jsonl");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *state = fx ? json_obj_get(fx, "state") : NULL;
        json_t *job = fx ? json_obj_get(fx, "job") : NULL;
        json_t *pv = fx ? json_obj_get(fx, "prev") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "_off") : NULL;
        cronjobs_record_persisted_error_recovery_core(state, job,
            pv && pv->type == JSON_STRING ? pv->str_val : NULL,
            nv ? (long long)nv->num_val : 0, ov ? (long long)ov->num_val : 0, "cron");
        char *sd = state ? json_dumps_default(state) : NULL;
        char fbuf[65536];
        snprintf(fbuf, sizeof(fbuf), "none");
        FILE *f = fopen("cron/persisted_error_recoveries.jsonl", "r");
        if (f) {
            size_t got = fread(fbuf, 1, sizeof(fbuf) - 1, f);
            fbuf[got] = '\0';
            fclose(f);
        }
        char pack[131072];
        snprintf(pack, sizeof(pack), "%s|%s", sd ? sd : "null", fbuf);
        WCUP_VALSTR(pack);
        free(sd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_persisted_error_recovery");
    }
    return 0;
}
