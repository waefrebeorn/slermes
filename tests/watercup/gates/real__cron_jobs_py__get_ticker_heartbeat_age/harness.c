/* gate: get_ticker_heartbeat_age -- fixtures content|null; pack kind only (ages use real now both sides) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern double cronjobs_ticker_heartbeat_age(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_ticker_heartbeat_age");
        remove("cron/ticker_heartbeat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "content") : NULL;
        if (cv && cv->type == JSON_STRING) {
            FILE *f = fopen("cron/ticker_heartbeat", "wb");
            if (f) { fputs(cv->str_val ? cv->str_val : "", f); fclose(f); }
        }
        double r = cronjobs_ticker_heartbeat_age();
        WCUP_VALSTR(r < 0 ? "none" : "age");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_ticker_heartbeat_age");
    }
    return 0;
}
