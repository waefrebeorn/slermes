/* gate: _record_persisted_error_recovery core
 * Fixtures "JOB|PREV|NOWISO|RECENT|COUNTER". Pack "<counter>|<recent>|<entry>|<file>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_record_persisted_core(const char *dir, const json_t *job,
                                              const char *previous_next_run,
                                              const char *rearmed_at,
                                              json_t *recent, long *counter);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("tel", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_persisted_error_recovery");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        const char *b3 = b2 ? strchr(b2 + 1, '|') : NULL;
        const char *b4 = b3 ? strchr(b3 + 1, '|') : NULL;
        char pack[16384];
        if (!b1 || !b2 || !b3 || !b4) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *err = NULL;
            char *js = strndup(fix, (size_t)(b1 - fix));
            char *prev = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *nowiso = strndup(b2 + 1, (size_t)(b3 - (b2 + 1)));
            char *rs = strndup(b3 + 1, (size_t)(b4 - (b3 + 1)));
            json_t *job = json_parse(js, &err);
            json_t *recent = json_parse(rs, &err);
            long counter = strtol(b4 + 1, NULL, 10);
            remove("tel/persisted_error_recoveries.jsonl");
            json_t *entry = cronjobs_record_persisted_core("tel", job, prev, nowiso, recent, &counter);
            char *edump = entry ? json_dumps_default(entry) : NULL;
            char *rdump = recent ? json_dumps_default(recent) : NULL;
            char fbuf[8192];
            fbuf[0] = '\0';
            FILE *f = fopen("tel/persisted_error_recoveries.jsonl", "rb");
            if (f) { size_t n = fread(fbuf, 1, sizeof(fbuf) - 1, f); fbuf[n] = '\0'; fclose(f); }
            char *w = fbuf;
            for (char *p = fbuf; *p; p++) {
                if (p[0] == '\r' && p[1] == '\n') { *w++ = '|'; p++; }
                else if (*p == '\n') *w++ = '|';
                else *w++ = *p;
            }
            *w = '\0';
            snprintf(pack, sizeof(pack), "%ld|%s|%s|%s", counter, rdump ? rdump : "null", edump ? edump : "null", fbuf);
            free(edump); free(rdump); free(js); free(prev); free(nowiso); free(rs);
            if (entry) json_free(entry);
            if (job) json_free(job);
            if (recent) json_free(recent);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_persisted_error_recovery");
    }
    return 0;
}
