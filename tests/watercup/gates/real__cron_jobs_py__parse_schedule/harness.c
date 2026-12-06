/* gate: parse_schedule core -- fixtures "SCHED|NOW_EPOCH|HERMES_OFF" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_parse_schedule_core(const char *schedule_in, long long now_epoch,
                                            long long hermes_off, const char **err_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_schedule");
        const char *fix = argv[i];
        const char *s1 = NULL, *s2 = NULL;
        for (const char *p = fix; *p; p++) {
            if (*p == '|') { s1 = s2; s2 = p; }
        }
        char pack[8192];
        if (!s1 || !s2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *sched = strndup(fix, (size_t)(s1 - fix));
            long long now = strtoll(s1 + 1, NULL, 10);
            long long off = strtoll(s2 + 1, NULL, 10);
            const char *kind = NULL;
            json_t *r = cronjobs_parse_schedule_core(sched, now, off, &kind);
            if (r) {
                char *dump = json_dumps_default(r);
                snprintf(pack, sizeof(pack), "ok|%s", dump ? dump : "");
                free(dump);
                json_free(r);
            } else {
                snprintf(pack, sizeof(pack), "raise:%s", kind ? kind : "invalid");
            }
            free(sched);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("parse_schedule");
    }
    return 0;
}
