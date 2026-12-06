/* gate: _jobs_file_stamp -- pack "none" or size only (mtime/ino are
 * per-file identity, not comparable across sides) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
extern char *cronjobs_jobs_file_stamp(void);
static void wf(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    if (f) { fputs(content, f); fclose(f); }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_jobs_file_stamp");
        remove("cron/jobs.json");
        if (strcmp(argv[i], "MISSING") != 0) wf("cron/jobs.json", argv[i]);
        char *r = cronjobs_jobs_file_stamp();
        char pack[128];
        if (!r) snprintf(pack, sizeof(pack), "none");
        else {
            /* stamp = "<mtime>|<size>|<ino>": keep size only */
            char *p1 = strchr(r, '|');
            char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
            if (p1 && p2) snprintf(pack, sizeof(pack), "size:%.*s", (int)(p2 - p1 - 1), p1 + 1);
            else snprintf(pack, sizeof(pack), "%s", r);
        }
        WCUP_VALSTR(pack);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_jobs_file_stamp");
    }
    return 0;
}
