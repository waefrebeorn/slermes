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

extern bool pet_sprite_exists(const char *spritesheet_path);
static void run_one(const char *arg) {
    WCUP_BEGIN("pet_sprite_exists");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char path[1024];
    temp_path(path, sizeof(path), "spritesheet.png");
    const json_t *fv = fx ? json_obj_get(fx, "file") : NULL;
    if (fv && fv->type == JSON_BOOL && fv->bool_val) mkfile(path);
    bool r = pet_sprite_exists(path);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("pet_sprite_exists");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
