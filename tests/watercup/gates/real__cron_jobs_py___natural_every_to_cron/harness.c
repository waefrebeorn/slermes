/* gate: _natural_every_to_cron -- pack expr or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cronjobs_pure_natural_every_to_cron(const char *rest);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_natural_every_to_cron");
        char *res = cronjobs_pure_natural_every_to_cron(argv[i]);
        WCUP_VALSTR(res ? res : "none");
        free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_natural_every_to_cron");
    }
    return 0;
}
