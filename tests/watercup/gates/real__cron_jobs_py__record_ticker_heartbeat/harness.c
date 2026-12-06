/* gate: record_ticker_heartbeat -- fixture {"success":0/1}; pack field shapes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_record_ticker_heartbeat(bool success);
static void shape_of(const char *path, char *out, size_t out_sz) {
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(out, out_sz, "none"); return; }
    char buf[256];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    /* shape: first field numeric -> T; second field present -> :P */
    char *sp = strchr(buf, ' ');
    int numeric = 1;
    for (char *q = buf; *q && *q != ' ' && *q != '\n'; q++)
        if (!((*q >= '0' && *q <= '9') || *q == '.')) numeric = 0;
    if (numeric && buf[0]) snprintf(out, out_sz, sp ? "T:P" : "T");
    else snprintf(out, out_sz, "%s", buf);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("record_ticker_heartbeat");
        remove("cron/ticker_heartbeat");
        remove("cron/ticker_last_success");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "success") : NULL;
        cronjobs_record_ticker_heartbeat(sv && sv->type == JSON_BOOL && sv->bool_val);
        char hb[64], sc[64];
        shape_of("cron/ticker_heartbeat", hb, sizeof(hb));
        shape_of("cron/ticker_last_success", sc, sizeof(sc));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s|%s", hb, sc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("record_ticker_heartbeat");
    }
    return 0;
}
