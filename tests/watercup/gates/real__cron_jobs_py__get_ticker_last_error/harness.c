/* gate: get_ticker_last_error core -- {"content": str|null}; pack msg/none */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_ticker_last_error_core(const char *path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_ticker_last_error");
        remove("cron/ticker_last_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "content") : NULL;
        if (cv && cv->type == JSON_STRING) {
            FILE *f = fopen("cron/ticker_last_error", "wb");
            if (f) { fputs(cv->str_val ? cv->str_val : "", f); fclose(f); }
        }
        char *r = cronjobs_ticker_last_error_core("cron/ticker_last_error");
        WCUP_VALSTR(r ? r : "none");
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_ticker_last_error");
    }
    return 0;
}
