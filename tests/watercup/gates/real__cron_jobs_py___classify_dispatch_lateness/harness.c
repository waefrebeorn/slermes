/* gate: _classify_dispatch_lateness -- fixtures "LATE|GRACE" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern const char *cronjobs_pure_classify_dispatch_lateness(double lateness_seconds, double grace_seconds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_dispatch_lateness");
        const char *bar = strchr(argv[i], '|');
        double late = bar ? strtod(argv[i], NULL) : 0;
        double grace = bar ? strtod(bar + 1, NULL) : 0;
        WCUP_VALSTR(cronjobs_pure_classify_dispatch_lateness(late, grace));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_dispatch_lateness");
    }
    return 0;
}
