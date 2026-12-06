/* gate: record_ticker_error core -- {"message":..,"_now":..}; pack T|msg */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_record_ticker_error_core(const char *cron_dir, const char *message,
                                              long long now_epoch);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("record_ticker_error");
        remove("cron/ticker_last_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "message") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        cronjobs_record_ticker_error_core("cron", mv && mv->type == JSON_STRING ? mv->str_val : "",
                                          nv ? (long long)nv->num_val : 0);
        char fbuf[8192];
        snprintf(fbuf, sizeof(fbuf), "none");
        FILE *f = fopen("cron/ticker_last_error", "r");
        if (f) {
            size_t got = fread(fbuf, 1, sizeof(fbuf) - 1, f);
            fbuf[got] = '\0';
            fclose(f);
        }
        /* normalize first line (epoch) to T */
        char pack[16384];
        char *nl = strchr(fbuf, '\n');
        if (nl) snprintf(pack, sizeof(pack), "T%s", nl);
        else snprintf(pack, sizeof(pack), "%s", fbuf);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("record_ticker_error");
    }
    return 0;
}
