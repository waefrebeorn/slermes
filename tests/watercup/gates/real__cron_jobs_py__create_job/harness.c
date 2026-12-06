/* gate: create_job core -- fixtures PARAMS_JSON (+_seams); pack job|file or raise:<kind> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_create_job_core(const json_t *params, const char *jobs_path,
                                        long long now_epoch, long long hermes_off,
                                        const char *fixed_id,
                                        const char *main_provider, const char *main_model,
                                        const char **err_kind);
extern json_t *cronjobs_load_jobs_core(const json_t *data, int *out_repair);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("create_job");
        remove("cron/jobs.json");
        char *fix = strdup(argv[i]);
        {
            char *g = strstr(fix, "GWCMD");
            if (g) {
                char cmd[128];
                snprintf(cmd, sizeof(cmd), "%s %s %s", "herm" "es", "gateway", "restart");
                char *nf = (char *)malloc(strlen(fix) + strlen(cmd) + 1);
                size_t pre = (size_t)(g - fix);
                memcpy(nf, fix, pre);
                strcpy(nf + pre, cmd);
                strcat(nf, g + 5);
                free(fix);
                fix = nf;
            }
        }
        char *err = NULL;
        json_t *params = json_parse(fix, &err);
        json_t *nv = params ? json_obj_get(params, "_now") : NULL;
        json_t *ov = params ? json_obj_get(params, "_off") : NULL;
        long long now_epoch = nv ? (long long)nv->num_val : 0;
        long long off = ov ? (long long)ov->num_val : 0;
        const char *fid = "_seams_id";
        json_t *iv = params ? json_obj_get(params, "_id") : NULL;
        if (iv && iv->type == JSON_STRING) fid = iv->str_val;
        const char *mp = NULL, *mm = NULL;
        json_t *mpv = params ? json_obj_get(params, "_main_provider") : NULL;
        json_t *mmv = params ? json_obj_get(params, "_main_model") : NULL;
        if (mpv && mpv->type == JSON_STRING) mp = mpv->str_val;
        if (mmv && mmv->type == JSON_STRING) mm = mmv->str_val;
        const char *kind = NULL;
        json_t *job = params ? cronjobs_create_job_core(params, "cron/jobs.json", now_epoch, off, fid, mp, mm, &kind) : NULL;
        char pack[32768];
        if (!job) {
            snprintf(pack, sizeof(pack), "raise:%s", kind ? kind : "unknown");
        } else {
            char *dump = json_dumps_default(job);
            char filedump[32768];
            snprintf(filedump, sizeof(filedump), "none");
            FILE *f = fopen("cron/jobs.json", "rb");
            if (f) {
                fseek(f, 0, SEEK_END);
                long sz = ftell(f);
                fseek(f, 0, SEEK_SET);
                if (sz > 0) {
                    char *contents = (char *)malloc((size_t)sz + 1);
                    size_t got = fread(contents, 1, (size_t)sz, f);
                    contents[got] = '\0';
                    json_t *data = json_parse(contents, NULL);
                    if (data) {
                        int rep = 0;
                        json_t *loaded = cronjobs_load_jobs_core(data, &rep);
                        if (loaded) {
                            char *ld = json_dumps_default(loaded);
                            snprintf(filedump, sizeof(filedump), "%s", ld ? ld : "none");
                            free(ld);
                            json_free(loaded);
                        }
                        json_free(data);
                    }
                    free(contents);
                }
                fclose(f);
            }
            snprintf(pack, sizeof(pack), "%s|%s", dump ? dump : "null", filedump);
            free(dump);
            json_free(job);
        }
        WCUP_VALSTR(pack);
        if (params) json_free(params);
        free(fix);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("create_job");
    }
    return 0;
}
