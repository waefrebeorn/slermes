/* gate: _epoch_file_age -- pack age in whole days (bucketed) or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
extern double cronjobs_epoch_file_age_at(const char *path);
static void wf(const char *content) {
    FILE *f = fopen("stamp.txt", "wb");
    if (f) { fputs(content, f); fclose(f); }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_epoch_file_age");
        remove("stamp.txt");
        char content[128];
        if (strcmp(argv[i], "MISSING") != 0) {
            if (strcmp(argv[i], "OLD") == 0) snprintf(content, sizeof(content), "%lld", (long long)time(NULL) - 90061);
            else if (strcmp(argv[i], "FUTURE") == 0) snprintf(content, sizeof(content), "%lld", (long long)time(NULL) + 5000);
            else if (strcmp(argv[i], "BOGUS") == 0) snprintf(content, sizeof(content), "notanumber");
            else snprintf(content, sizeof(content), "%s", argv[i]);
            wf(content);
        }
        double a = cronjobs_epoch_file_age_at("stamp.txt");
        char pack[64];
        if (a < 0) snprintf(pack, sizeof(pack), "none");
        else snprintf(pack, sizeof(pack), "%lld", (long long)(a / 86400.0));
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_epoch_file_age");
    }
    return 0;
}
