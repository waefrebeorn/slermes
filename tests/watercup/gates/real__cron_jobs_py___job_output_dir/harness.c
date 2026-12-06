/* gate: _job_output_dir -- fixtures are job ids; HERMES_HOME="." */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cronjobs_job_output_dir(const char *job_id, char **err);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("HERMES_HOME", ".", 1);
    setenv("SLERMES_HOME", ".", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_job_output_dir");
        char *err = NULL;
        char *r = cronjobs_job_output_dir(argv[i], &err);
        char pack[1024];
        if (!r) snprintf(pack, sizeof(pack), "raise");
        else {
            for (char *p = r; *p; p++) if (*p == '\\') *p = '/';
            snprintf(pack, sizeof(pack), "%s", r && strncmp(r, "./", 2) == 0 ? r + 2 : r);
        }
        WCUP_VALSTR(pack);
        free(r); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_job_output_dir");
    }
    return 0;
}
