/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"


static void temp_path(char *out, size_t outsz, const char *fx) {
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    snprintf(out, outsz, "%s/wc_pet_%ld_%ld/%s", td, (long)getpid(), counter, fx);
}
static void mkfile(const char *path) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", path);
    for (char *q = buf + 1; *q; q++) {
        if (*q == '/') { *q = '\0'; mkdir(buf, 0777); *q = '/'; }
    }
    FILE *f = fopen(path, "w");
    if (f) fclose(f);
}

extern bool shk_script_is_executable(const char *script_path);
static void run_one(const char *arg) {
    WCUP_BEGIN("shk_script_is_executable");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char rootbuf[1024];
    temp_path(rootbuf, sizeof(rootbuf), "hook.py");
    const json_t *fv = fx ? json_obj_get(fx, "file") : NULL;
    if (fv && fv->type == JSON_BOOL && fv->bool_val) mkfile(rootbuf);
    const json_t *cv = fx ? json_obj_get(fx, "command_kind") : NULL;
    const char *kind = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    char cmd[1400];
    if (strcmp(kind, "bare") == 0) snprintf(cmd, sizeof(cmd), "%s", rootbuf);
    else if (strcmp(kind, "interp") == 0) snprintf(cmd, sizeof(cmd), "python3 %s", rootbuf);
    else if (strcmp(kind, "quoted") == 0) snprintf(cmd, sizeof(cmd), "\"%s\"", rootbuf);
    else snprintf(cmd, sizeof(cmd), "%s", rootbuf);
    bool r = shk_script_is_executable(cmd);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("shk_script_is_executable");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
