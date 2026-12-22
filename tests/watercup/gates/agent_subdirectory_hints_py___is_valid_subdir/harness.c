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
static void temp_root(char *out, size_t outsz) {
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    snprintf(out, outsz, "%s/wc_subdir_%ld_%ld/work", td, (long)getpid(), counter);
    mkdirs(out);
}

extern bool shi_is_valid_subdir_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("shi_is_valid_subdir_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char root[512];
    temp_root(root, sizeof(root));
    const json_t *dv = fx ? json_obj_get(fx, "dirs") : NULL;
    if (dv && dv->type == JSON_ARRAY) {
        for (size_t i = 0; i < dv->c.count; i++) {
            json_t *e = dv->c.items[i];
            if (!e || e->type != JSON_STRING || !e->str_val) continue;
            char full[1024];
            snprintf(full, sizeof(full), "%s/%s", root, e->str_val);
            mkdirs(full);
        }
    }
    char path[1024];
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    snprintf(path, sizeof(path), "%s/%s", root,
             (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "");
    json_t *jfx = json_object();
    json_set(jfx, "path", json_string(path));
    json_set(jfx, "working_dir", json_string(root));
    const json_t *lv = fx ? json_obj_get(fx, "loaded") : NULL;
    json_t *loaded = json_array();
    if (lv && lv->type == JSON_ARRAY) {
        for (size_t i = 0; i < lv->c.count; i++) {
            json_t *e = lv->c.items[i];
            if (!e || e->type != JSON_STRING || !e->str_val) continue;
            char full[1024];
            snprintf(full, sizeof(full), "%s/%s", root, e->str_val);
            json_append(loaded, json_string(full));
        }
    }
    json_set(jfx, "loaded", loaded);
    bool r = shi_is_valid_subdir_json(jfx);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("shi_is_valid_subdir_json");
    json_free(jfx);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
