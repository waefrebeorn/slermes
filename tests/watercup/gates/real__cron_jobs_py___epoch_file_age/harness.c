/* gate: _epoch_file_age core -- {"content": str|null, "_now": epoch} pack %g/none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern double cronjobs_epoch_file_age_core(const char *path, long long now_epoch);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_epoch_file_age");
        remove("cron/ticker_heartbeat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "content") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "_now") : NULL;
        if (cv && cv->type == JSON_STRING) {
            FILE *f = fopen("cron/ticker_heartbeat", "wb");
            if (f) { fputs(cv->str_val ? cv->str_val : "", f); fclose(f); }
        }
        double r = cronjobs_epoch_file_age_core("cron/ticker_heartbeat", nv ? (long long)nv->num_val : 0);
        char pack[128];
        if (r < 0) snprintf(pack, sizeof(pack), "none");
        else snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_epoch_file_age");
    }
    return 0;
}
