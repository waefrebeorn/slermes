/* gate: _jobs_lock behavior -- pack acquired:file-exists inside, reacquire after */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
extern int cronjobs_lock(void);
extern void cronjobs_unlock(int fd);
static int exists(const char *p) { struct stat st; return stat(p, &st) == 0 ? 1 : 0; }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_jobs_lock");
        int fd = cronjobs_lock();
        int inside = exists("cron/.jobs.lock");
        cronjobs_unlock(fd);
        int fd2 = cronjobs_lock();
        int second = fd2 >= 0 ? 1 : 0;
        cronjobs_unlock(fd2);
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d:%d", fd >= 0 ? 1 : 0, inside, second);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_jobs_lock");
    }
    return 0;
}
