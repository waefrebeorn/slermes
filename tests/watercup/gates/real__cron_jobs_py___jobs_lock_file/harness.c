/* gate: _jobs_lock_file -- pack ".jobs.lock" shape */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cronjobs_jobs_lock_file(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_jobs_lock_file");
        char *r = cronjobs_jobs_lock_file();
        char pack[256];
        if (!r) snprintf(pack, sizeof(pack), "null");
        else {
            const char *base = strrchr(r, '/');
            if (!base) base = strrchr(r, '\\');
            snprintf(pack, sizeof(pack), "%s", base ? base + 1 : r);
        }
        WCUP_VALSTR(pack);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_jobs_lock_file");
    }
    return 0;
}
