/* gate: ensure_dirs -- fixtures "run"; pack cron:output existence */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
extern int cronjobs_ensure_dirs(void);
static int exists(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 ? 1 : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    remove("cron");
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("ensure_dirs");
        (void)cronjobs_ensure_dirs();
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d", exists("cron"), exists("cron/output"));
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("ensure_dirs");
    }
    return 0;
}
