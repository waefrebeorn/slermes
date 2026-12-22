/* gate: agent_curator_py__is_paused
 * Wired harness (was a traced copy passing argv as home).
 * Fixture {"state": {...}|null}: temp home with
 * skills/.curator_state holding the serialized state
 * (absent state -> no file -> defaults). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool cur_is_paused(const char *hermes_home);

static void run_one(const char *arg) {
    WCUP_BEGIN("cur_is_paused");
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    static int counter = 0;
    counter++;
    char home[1000];
    snprintf(home, sizeof(home), "%swc_paused_home_%lu_%d", td,
             (unsigned long)GetCurrentProcessId(), counter);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *st = fx ? json_obj_get(fx, "state") : NULL;
    if (st && st->type == JSON_OBJECT) {
        char skills[1100];
        snprintf(skills, sizeof(skills), "%s/skills", home);
        mkdir(skills);
        char path[1200];
        snprintf(path, sizeof(path), "%s/.curator_state", skills);
        char *text = json_serialize(st);
        FILE *fh = fopen(path, "w");
        if (fh && text) { fputs(text, fh); fclose(fh); }
        free(text);
    }
    bool result = cur_is_paused(home);
    WCUP_VALSTR(result ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cur_is_paused");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cur_is_paused <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
