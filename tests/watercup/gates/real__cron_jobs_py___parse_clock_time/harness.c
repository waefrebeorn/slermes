/* gate: _parse_clock_time -- pack "h:m" or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern bool cronjobs_pure_parse_clock_time(const char *text, int *hour_out, int *minute_out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_clock_time");
        int h = 0, m = 0;
        bool ok = cronjobs_pure_parse_clock_time(argv[i], &h, &m);
        char pack[64];
        if (ok) snprintf(pack, sizeof(pack), "%d:%d", h, m);
        else snprintf(pack, sizeof(pack), "none");
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_clock_time");
    }
    return 0;
}
