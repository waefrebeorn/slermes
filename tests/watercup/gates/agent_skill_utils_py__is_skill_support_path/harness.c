/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include <windows.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool skill_is_support_path_root(const char *path, const char *root);
static void mkdirs(const char *p) {
    char buf[1024];
    size_t n = strlen(p);
    if (n >= sizeof(buf)) return;
    memcpy(buf, p, n + 1);
    for (size_t i = 1; i < n; i++) {
        if (buf[i] == '/') { buf[i] = '\0'; mkdir(buf, 0777); buf[i] = '/'; }
    }
    mkdir(buf, 0777);
}
static void run_one(const char *arg) {
    WCUP_BEGIN("skill_is_support_path_root");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    static long counter = 0;
    counter++;
    char tmpl[256];
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    snprintf(tmpl, sizeof(tmpl), "%s/wc_skill_%ld_%ld", td, (long)getpid(), counter);
    mkdirs(tmpl);
    const json_t *sv = fx ? json_obj_get(fx, "skill_md") : NULL;
    if (sv && sv->type == JSON_ARRAY) {
        for (size_t i = 0; i < sv->c.count; i++) {
            json_t *e = sv->c.items[i];
            if (!e || e->type != JSON_STRING || !e->str_val) continue;
            char full[1024];
            snprintf(full, sizeof(full), "%s/%s", tmpl, e->str_val);
            mkdirs(full);
            FILE *f = fopen(full, "w");
            if (f) fclose(f);
        }
    }
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
    bool r = skill_is_support_path_root(path, tmpl);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("skill_is_support_path_root");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
