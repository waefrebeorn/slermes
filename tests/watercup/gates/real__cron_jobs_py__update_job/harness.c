/* gate: update_job core -- fixtures {"jobs":[...],"id":..,"updates":{..},"_now":..,"_off":..}
 * pack result|stored or raise:<kind> / none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_update_job_core(json_t *jobs, const char *job_id, const json_t *updates_in,
                                        long long now_epoch, long long hermes_off,
                                        const char *main_provider, const char *main_model,
                                        const char **err_kind, int *found);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("update_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *jobs = fx ? json_obj_get(fx, "jobs") : NULL;
        json_t *idv = fx ? json_obj_get(fx, "id") : NULL;
        json_t *upd = fx ? json_obj_get(fx, "updates") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        json_t *ov = fx ? json_obj_get(fx, "_off") : NULL;
        const char *mp = NULL, *mm = NULL;
        json_t *mpv = fx ? json_obj_get(fx, "_main_provider") : NULL;
        json_t *mmv = fx ? json_obj_get(fx, "_main_model") : NULL;
        if (mpv && mpv->type == JSON_STRING) mp = mpv->str_val;
        if (mmv && mmv->type == JSON_STRING) mm = mmv->str_val;
        const char *kind = NULL;
        int found = 0;
        json_t *r = (jobs && idv && idv->type == JSON_STRING)
            ? cronjobs_update_job_core(jobs, idv->str_val, upd,
                                       nv ? (long long)nv->num_val : 0,
                                       ov ? (long long)ov->num_val : 0,
                                       mp, mm, &kind, &found)
            : NULL;
        char pack[65536];
        if (kind) {
            snprintf(pack, sizeof(pack), "raise:%s", kind);
        } else if (!found) {
            snprintf(pack, sizeof(pack), "none");
        } else {
            char *rd = r ? json_dumps_default(r) : NULL;
            char *jd = jobs ? json_dumps_default(jobs) : NULL;
            snprintf(pack, sizeof(pack), "%s|%s", rd ? rd : "null", jd ? jd : "null");
            free(rd);
            free(jd);
            if (r) json_free(r);
        }
        WCUP_VALSTR(pack);
        { FILE*_f=fopen("C:/Users/eman5/slermes/tests/watercup/build/_upd_pack.txt","a"); if(_f){fprintf(_f,"%s\n@@@\n",pack);fclose(_f);} }
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("update_job");
    }
    return 0;
}
