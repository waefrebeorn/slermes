/* gate: _prune_job_output -- sandbox dir fixtures; pack "<deleted>|<remaining sorted>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"
extern int cronjobs_prune_job_output(const char *dir, int keep);
static int cmp_asc(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("out", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prune_job_output");
        /* fixture format KEEP:name1,name2,... (creates .md files) */
        const char *fix = argv[i];
        const char *colon = strchr(fix, ':');
        int keep = colon ? atoi(fix) : 0;
        /* clean dir */
        {
            DIR *d = opendir("out");
            if (d) {
                struct dirent *e;
                while ((e = readdir(d))) {
                    if (e->d_name[0] == '.') continue;
                    char full[512];
                    snprintf(full, sizeof(full), "out/%s", e->d_name);
                    remove(full);
                }
                closedir(d);
            }
        }
        if (colon) {
            char *copy = strdup(colon + 1);
            char *save = NULL;
            for (char *tok = strtok_r(copy, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
                char full[512];
                snprintf(full, sizeof(full), "out/%s", tok);
                FILE *f = fopen(full, "wb");
                if (f) { fputs("x", f); fclose(f); }
            }
            free(copy);
        }
        int deleted = cronjobs_prune_job_output("out", keep);
        /* remaining names sorted ascending */
        char *names[64];
        int nn = 0;
        DIR *d = opendir("out");
        if (d) {
            struct dirent *e;
            while ((e = readdir(d)) && nn < 64) {
                if (e->d_name[0] == '.') continue;
                names[nn++] = strdup(e->d_name);
            }
            closedir(d);
        }
        qsort(names, nn, sizeof(char *), cmp_asc);
        char pack[4096];
        size_t w = (size_t)snprintf(pack, sizeof(pack), "%d|", deleted);
        for (int k = 0; k < nn; k++) {
            w += (size_t)snprintf(pack + w, sizeof(pack) - w, "%s%s", k ? "," : "", names[k]);
            free(names[k]);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prune_job_output");
    }
    return 0;
}
