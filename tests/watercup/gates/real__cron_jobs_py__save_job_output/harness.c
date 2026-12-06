/* gate: _save_job_output core -- {"job":..,"output":..,"keep":n,"_now":..,"_off":..,"existing":[names]} pack rel|files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <dirent.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_save_job_output_core(const char *cron_dir, const char *job_id,
                                           const char *output,
                                           long long now_epoch, long long hermes_off,
                                           int keep);
static long long jnum(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0;
}
static const char *jstr(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
static void list_md(const char *dir, char *out, size_t out_sz) {
    out[0] = '\0';
    DIR *d = opendir(dir);
    if (!d) return;
    json_t *names = json_array();
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        const char *nm = de->d_name;
        size_t nl = strlen(nm);
        if (nl > 3 && strcmp(nm + nl - 3, ".md") == 0)
            json_append(names, json_string(nm));
    }
    closedir(d);
    for (size_t i = 0; i < names->c.count; i++) {
        for (size_t k = i + 1; k < names->c.count; k++) {
            const char *a = (names->c.items[i] ? names->c.items[i]->str_val : NULL);
            const char *b = (names->c.items[k] ? names->c.items[k]->str_val : NULL);
            if (a && b && strcmp(a, b) > 0) {
                json_t *tmp = names->c.items[i];
                names->c.items[i] = names->c.items[k];
                names->c.items[k] = tmp;
            }
        }
    }
    char *dump = json_dumps_default(names);
    snprintf(out, out_sz, "%s", dump ? dump : "[]");
    free(dump);
    json_free(names);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("save_job_output");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        /* fresh sandbox per fixture: cron/output/<job> with existing files */
        char odir[4096];
        snprintf(odir, sizeof(odir), "out_%d/output/%s", i, "j1");
        { char cmd[8192]; snprintf(cmd, sizeof(cmd), "out_%d", i); _mkdir(cmd);
          snprintf(cmd, sizeof(cmd), "out_%d/output", i); _mkdir(cmd);
          _mkdir(odir); }
        json_t *existing = fx ? json_obj_get(fx, "existing") : NULL;
        if (existing && existing->type == JSON_ARRAY) {
            for (size_t k = 0; k < existing->c.count; k++) {
                const char *nm = (existing->c.items[k] ? existing->c.items[k]->str_val : NULL);
                char p[4096];
                snprintf(p, sizeof(p), "%s/%s", odir, nm ? nm : "");
                FILE *f = fopen(p, "w");
                if (f) { fputs("old", f); fclose(f); }
            }
        }
        char cdir[4096];
        snprintf(cdir, sizeof(cdir), "out_%d", i);
        char *rel = cronjobs_save_job_output_core(cdir, "j1",
            jstr(fx, "output") ? jstr(fx, "output") : "",
            jnum(fx, "_now"), jnum(fx, "_off"), (int)jnum(fx, "keep"));
        char listing[65536];
        list_md(odir, listing, sizeof(listing));
        char first_content[65536];
        snprintf(first_content, sizeof(first_content), "none");
        if (rel) {
            char p[4096];
            snprintf(p, sizeof(p), "%s/%s", cdir, rel);
            FILE *f = fopen(p, "r");
            if (f) {
                size_t got = fread(first_content, 1, sizeof(first_content) - 1, f);
                first_content[got] = '\0';
                fclose(f);
            }
        }
        char pack[262144];
        snprintf(pack, sizeof(pack), "%s|%s|%s", rel ? rel : "null", listing, first_content);
        WCUP_VALSTR(pack);
        free(rel);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("save_job_output");
    }
    return 0;
}
