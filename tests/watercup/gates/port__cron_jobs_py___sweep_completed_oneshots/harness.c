/* gate: _sweep_completed_oneshots core -- pack "<removed>|<jobs dump>|<ids dump>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool sweep_completed_oneshots_core(json_t *raw_jobs, long long now_epoch,
                                          double retention_days, long long hermes_off,
                                          json_t *removed_ids);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sweep_completed_oneshots");
        const char *fix = argv[i];
        const char *b1 = strrchr(fix, '|');
        const char *b2 = b1 ? memchr(fix, 0, 0) : NULL;
        (void)b2;
        /* last three fields are numeric params; jobs json is everything before them */
        const char *seps[3];
        int nsep = 0;
        for (const char *p = fix + strlen(fix); p > fix && nsep < 3;) {
            p--;
            if (*p == '|') seps[nsep++] = p;
        }
        char pack[16384];
        if (nsep < 3) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *err = NULL;
            char *jobs_s = strndup(fix, (size_t)(seps[2] - fix));
            json_t *jobs = json_parse(jobs_s, &err);
            long long now = strtoll(seps[2] + 1, NULL, 10);
            double retention = strtod(seps[1] + 1, NULL);
            long long off = strtoll(seps[0] + 1, NULL, 10);
            json_t *removed_ids = json_array();
            int removed = sweep_completed_oneshots_core(jobs, now, retention, off, removed_ids);
            char *jdump = jobs ? json_dumps_default(jobs) : NULL;
            char *idump = json_dumps_default(removed_ids);
            snprintf(pack, sizeof(pack), "%d|%s|%s", removed ? 1 : 0, jdump ? jdump : "null", idump ? idump : "null");
            free(jdump); free(idump); free(jobs_s);
            if (jobs) json_free(jobs);
            json_free(removed_ids);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sweep_completed_oneshots");
    }
    return 0;
}
