/* gate: real__cron_jobs_py___canonical_skill_ref
 *
 * Fixtures "RAW|ROOT" (ROOT "-" = none). Pack the canonical ref. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
extern char *cronjobs_canonical_skill_ref_core(const char *raw, const char *primary_root);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_canonical_skill_ref");
        const char *fix = argv[i];
        const char *bar = strrchr(fix, '|');
        char *raw = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        const char *root_s = bar ? bar + 1 : "-";
        char cwd[4096];
        if (!_getcwd(cwd, sizeof(cwd))) cwd[0] = '\0';
        char rootbuf[4096];
        const char *root = NULL;
        if (strcmp(root_s, "-") != 0) {
            snprintf(rootbuf, sizeof(rootbuf), "%s/%s", cwd, root_s);
            root = rootbuf;
        }
        if (raw[0] == '~') {
            setenv("USERPROFILE", cwd, 1);
            setenv("HOME", cwd, 1);
        }
        char *r = cronjobs_canonical_skill_ref_core(raw, root);
        WCUP_VALSTR(r ? r : "NULL");
        free(r); free(raw);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_canonical_skill_ref");
    }
    return 0;
}
