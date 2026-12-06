/* gate: _save_jobs_unlocked core -- {"disk": str|null, "jobs": [...], "removed": [...]|null, "replace": 0/1, "_nowiso": ..} pack file-dump/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_save_jobs_core(const json_t *jobs, const json_t *removed_ids, int replace,
                                    const char *jobs_path, const char *now_iso_str, int *out_corrupt);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_save_jobs_unlocked");
        remove("cron/jobs.json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *dv = fx ? json_obj_get(fx, "disk") : NULL;
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *rem = fx ? json_obj_get(fx, "removed") : NULL;
        json_t *rep = fx ? json_obj_get(fx, "replace") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_nowiso") : NULL;
        if (dv && dv->type == JSON_STRING) {
            FILE *f = fopen("cron/jobs.json", "wb");
            if (f) { fputs(dv->str_val ? dv->str_val : "", f); fclose(f); }
        }
        int corrupt = 0;
        bool ok = jobs ? cronjobs_save_jobs_core(jobs, rem,
            (rep && rep->type == JSON_BOOL && rep->bool_val) ? 1 : 0,
            "cron/jobs.json", nv && nv->type == JSON_STRING ? nv->str_val : "", &corrupt) : false;
        char pack[65536];
        if (corrupt) {
            snprintf(pack, sizeof(pack), "raise:corrupt");
        } else if (!ok) {
            snprintf(pack, sizeof(pack), "raise:io");
        } else {
            FILE *f = fopen("cron/jobs.json", "rb");
            char fbuf[32768];
            snprintf(fbuf, sizeof(fbuf), "none");
            if (f) {
                size_t got = fread(fbuf, 1, sizeof(fbuf) - 1, f);
                fbuf[got] = '\0';
                fclose(f);
            }
            char *perr = NULL;
            json_t *data = json_parse(fbuf, &perr);
            char *dump = data ? json_dumps_default(data) : NULL;
            snprintf(pack, sizeof(pack), "%s", dump ? dump : fbuf);
            free(dump);
            if (data) json_free(data);
            free(perr);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_save_jobs_unlocked");
    }
    return 0;
}
