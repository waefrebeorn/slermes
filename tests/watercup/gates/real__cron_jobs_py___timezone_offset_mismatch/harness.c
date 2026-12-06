/* gate: _timezone_offset_mismatch core -- fixtures "E1|O1|E2|O2" ("-" = naive) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern int cronjobs_timezone_offset_mismatch_core(long long stored_off, int stored_aware, long long current_off, int current_aware);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_timezone_offset_mismatch");
        const char *fix = argv[i];
        char *parts[4];
        char *copy = strdup(fix);
        int n = 0;
        char *save = NULL;
        for (char *tok = strtok_r(copy, "|", &save); tok && n < 4; tok = strtok_r(NULL, "|", &save))
            parts[n++] = tok;
        long long e1 = n > 0 ? strtoll(parts[0], NULL, 10) : 0;
        int a1 = n > 1 && strcmp(parts[1], "-") != 0;
        long long o1 = a1 ? strtoll(parts[1], NULL, 10) : 0;
        long long e2 = n > 2 ? strtoll(parts[2], NULL, 10) : 0;
        int a2 = n > 3 && strcmp(parts[3], "-") != 0;
        long long o2 = a2 ? strtoll(parts[3], NULL, 10) : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", cronjobs_timezone_offset_mismatch_core(o1, a1, o2, a2));
        WCUP_VALSTR(pack);
        free(copy);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_timezone_offset_mismatch");
    }
    return 0;
}
