/* gate: _classify_dispatch_lateness core -- "LAT|GRACE" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern const char *cronjobs_classify_dispatch_lateness_core(double lateness_seconds, long long grace_seconds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_dispatch_lateness");
        const char *bar = strchr(argv[i], '|');
        double lat = bar ? atof(argv[i]) : 0.0;
        long long grace = bar ? atoll(bar + 1) : 0;
        WCUP_VALSTR(cronjobs_classify_dispatch_lateness_core(lat, grace));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_dispatch_lateness");
    }
    return 0;
}
