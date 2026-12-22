/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


#include <windows.h>
#include <unistd.h>
extern bool filter_silence_narration_enabled(const char *config_path);
static void run_one(const char *arg) {
    WCUP_BEGIN("filter_silence_narration_enabled");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    unsetenv("HERMES_FILTER_SILENCE_NARRATION");
    const json_t *cv = fx ? json_obj_get(fx, "config_missing_attr") : NULL;
    bool absent = cv && cv->type == JSON_BOOL && cv->bool_val;
    const json_t *fv = fx ? json_obj_get(fx, "filter") : NULL;
    char tmpl[512];
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    snprintf(tmpl, sizeof(tmpl), "%s/wc_silence_%ld_%ld.yaml", td, (long)getpid(), counter);
    char *path = NULL;
    if (!absent) {
        FILE *f = fopen(tmpl, "w");
        if (f) {
            const char *val = (fv && fv->type == JSON_BOOL && fv->bool_val) ? "true" : "false";
            fprintf(f, "gateway:\n  filter_silence_narration: %s\n", val);
            fclose(f);
            path = tmpl;
        }
    } else {
        FILE *f = fopen(tmpl, "w");
        if (f) { fprintf(f, "gateway:\n  other: 1\n"); fclose(f); path = tmpl; }
    }
    bool r = filter_silence_narration_enabled(path);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("filter_silence_narration_enabled");
    if (path) remove(path);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
