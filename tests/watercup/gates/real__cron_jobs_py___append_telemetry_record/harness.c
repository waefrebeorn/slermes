/* gate: _append_telemetry_record core -- {"filename":..,"entry":..,"recent":[...]} pack recent|file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_append_telemetry_record_core(json_t *recent, const json_t *entry,
                                                  const char *cron_dir, const char *filename);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_append_telemetry_record");
        remove("cron/telemetry_test.jsonl");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *recent = fx ? json_obj_get(fx, "recent") : NULL;
        json_t *entry = fx ? json_obj_get(fx, "entry") : NULL;
        json_t *fnv = fx ? json_obj_get(fx, "filename") : NULL;
        cronjobs_append_telemetry_record_core(recent, entry, "cron",
                                              fnv && fnv->type == JSON_STRING ? fnv->str_val : "telemetry_test.jsonl");
        char *rd = recent ? json_dumps_default(recent) : NULL;
        char fbuf[65536];
        snprintf(fbuf, sizeof(fbuf), "none");
        FILE *f = fopen("cron/telemetry_test.jsonl", "r");
        if (f) {
            size_t got = fread(fbuf, 1, sizeof(fbuf) - 1, f);
            fbuf[got] = '\0';
            fclose(f);
        }
        char pack[131072];
        snprintf(pack, sizeof(pack), "%s|%s", rd ? rd : "null", fbuf);
        WCUP_VALSTR(pack);
        free(rd);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_append_telemetry_record");
    }
    return 0;
}
