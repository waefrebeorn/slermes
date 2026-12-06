/* gate: clear_ticker_error core -- fixture {"present":0/1}; pack exists-after */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <sys/stat.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_clear_ticker_error_core(const char *path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("clear_ticker_error");
        remove("cron/ticker_last_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "present") : NULL;
        if (pv && pv->type == JSON_BOOL && pv->bool_val) {
            FILE *f = fopen("cron/ticker_last_error", "wb");
            if (f) { fputs("1\nerr\n", f); fclose(f); }
        }
        struct stat stb;
        int before = stat("cron/ticker_last_error", &stb) == 0 ? 1 : 0;
        cronjobs_clear_ticker_error_core("cron/ticker_last_error");
        struct stat st;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d|%d", before, stat("cron/ticker_last_error", &st) == 0 ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clear_ticker_error");
    }
    return 0;
}
