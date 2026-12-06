/* gate: _fire_job_lock behavior -- pack acquired|lockfile-present */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <dirent.h>
#include "watercup.h"
extern int cronjobs_fire_job_lock(const char *job_id);
extern void cronjobs_fire_job_lock_release(int fd);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fire_job_lock");
        int fd = cronjobs_fire_job_lock("j1");
        int found = 0;
        DIR *d = opendir("cron");
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (strncmp(de->d_name, ".fire-", 6) == 0) found = 1;
            }
            closedir(d);
        }
        if (fd >= 0) cronjobs_fire_job_lock_release(fd);
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d", fd >= 0 ? 1 : 0, found);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fire_job_lock");
    }
    return 0;
}
