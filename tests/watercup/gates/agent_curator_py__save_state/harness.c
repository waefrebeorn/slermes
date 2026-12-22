/* gate: wired — cur_save_state sorted indent-2 file render */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cur_save_state(const char *hermes_home, const char *data_json);

static void run_one(const char *arg) {
    WCUP_BEGIN("cur_save_state");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    char home[1024];
    snprintf(home, sizeof(home), "%s/wc_curstate_%ld_%ld", td, (long)getpid(), counter);
    mkdir(home, 0777);
    const json_t *data = fx ? json_obj_get(fx, "data") : NULL;
    char *compact = data ? json_serialize(data) : strdup("null");
    int rc = cur_save_state(home, compact);
    free(compact);
    char path[1200];
    snprintf(path, sizeof(path), "%s/skills/.curator_state", home);
    char out[8192];
    size_t pos = 0;
    out[0] = '\0';
    if (rc == 0) {
        FILE *f = fopen(path, "rb");
        if (f) {
            char chunk[1024];
            size_t n;
            while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0) {
                for (size_t i = 0; i < n && pos + 3 < sizeof(out); i++) {
                    unsigned char c = (unsigned char)chunk[i];
                    if (c == '\n') { out[pos++] = 92; out[pos++] = 'n'; }
                    else out[pos++] = (char)c;
                }
            }
            fclose(f);
        }
    }
    out[pos] = '\0';
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cur_save_state");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
