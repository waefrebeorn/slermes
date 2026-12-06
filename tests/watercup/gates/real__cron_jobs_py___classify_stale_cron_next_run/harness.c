/* gate: _classify_stale_cron_next_run core -- "SCHED|RE|RO|E|O" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern const char *cronjobs_classify_stale_core(const json_t *schedule,
                                                long long raw_epoch, long long raw_off, int raw_aware,
                                                long long epoch, long long off, int aware);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_stale_cron_next_run");
        const char *fix = argv[i];
        /* separators in forward order: before RE, RO, E, O (sched JSON has no '|') */
        const char *fw[5];
        int nfw = 0;
        for (const char *p = fix; *p && nfw < 5; p++)
            if (*p == '|') fw[nfw++] = p;
        char pack[128];
        if (nfw < 4) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *err = NULL;
            char *sched_s = strndup(fix, (size_t)(fw[0] - fix));
            json_t *sched = json_parse(sched_s, &err);
            char tok_re[64], tok_ro[64], tok_e[64], tok_o[64];
            size_t l1 = (size_t)(fw[1] - (fw[0] + 1)); if (l1 >= sizeof(tok_re)) l1 = sizeof(tok_re) - 1;
            memcpy(tok_re, fw[0] + 1, l1); tok_re[l1] = '\0';
            size_t l2 = (size_t)(fw[2] - (fw[1] + 1)); if (l2 >= sizeof(tok_ro)) l2 = sizeof(tok_ro) - 1;
            memcpy(tok_ro, fw[1] + 1, l2); tok_ro[l2] = '\0';
            size_t l3 = (size_t)(fw[3] - (fw[2] + 1)); if (l3 >= sizeof(tok_e)) l3 = sizeof(tok_e) - 1;
            memcpy(tok_e, fw[2] + 1, l3); tok_e[l3] = '\0';
            snprintf(tok_o, sizeof(tok_o), "%s", fw[3] + 1);
            long long re = strtoll(tok_re, NULL, 10);
            int ra = strcmp(tok_ro, "-") != 0;
            long long ro = ra ? strtoll(tok_ro, NULL, 10) : 0;
            long long e = strtoll(tok_e, NULL, 10);
            int aw = strcmp(tok_o, "-") != 0;
            long long off = aw ? strtoll(tok_o, NULL, 10) : 0;
            const char *r = cronjobs_classify_stale_core(sched, re, ro, ra, e, off, aw);
            snprintf(pack, sizeof(pack), "%s", r ? r : "NULL");
            free(sched_s);
            if (sched) json_free(sched);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_stale_cron_next_run");
    }
    return 0;
}
