/* gate: get_cron_output_dir -- HERMES_HOME fixtures; pack path */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cronjobs_get_cron_output_dir_core(const char *store_output_dir);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_cron_output_dir");
        char *r = cronjobs_get_cron_output_dir_core(argv[i]);
        WCUP_VALSTR(r ? r : "NULL");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_cron_output_dir");
    }
    return 0;
}
