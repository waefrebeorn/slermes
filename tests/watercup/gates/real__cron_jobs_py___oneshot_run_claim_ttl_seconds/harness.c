/* gate: _oneshot_run_claim_ttl_seconds -- fixtures raw env values ("" = unset) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern double cronjobs_oneshot_run_claim_ttl_seconds(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_oneshot_run_claim_ttl_seconds");
        if (argv[i][0] == '\0') unsetenv("HERMES_CRON_TIMEOUT");
        else setenv("HERMES_CRON_TIMEOUT", argv[i], 1);
        double r = cronjobs_oneshot_run_claim_ttl_seconds();
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_oneshot_run_claim_ttl_seconds");
    }
    return 0;
}
