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

extern bool shi_is_excluded_json(const char *path, const char *working_dir);
static void run_one(const char *arg) {
    WCUP_BEGIN("shi_is_excluded_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char root[512];
    temp_root(root, sizeof(root));
    char path[1024];
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    snprintf(path, sizeof(path), "%s/%s", root,
             (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "");
    bool r = shi_is_excluded_json(path, root);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("shi_is_excluded_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
