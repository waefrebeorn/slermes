/* gate: _ensure_aware core -- fixtures "EPOCH|FROM_OFF|TARGET_OFF"
 * (FROM_OFF "-" = naive wall time). Pack "<epoch>|<target wall>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern void cronjobs_ensure_aware_core(long long wall_or_epoch, int aware, long long from_off,
                                       long long target_off,
                                       long long *epoch_out, long long *wall_out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_aware");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[128];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            long long epoch = strtoll(fix, NULL, 10);
            int aware = !(b1[1] == '-' && b1[2] == '|');
            long long from_off = aware ? strtoll(b1 + 1, NULL, 10) : 0;
            long long target_off = strtoll(b2 + 1, NULL, 10);
            long long eo = 0, wo = 0;
            cronjobs_ensure_aware_core(epoch, aware, from_off, target_off, &eo, &wo);
            snprintf(pack, sizeof(pack), "%lld|%lld", eo, wo);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_aware");
    }
    return 0;
}
