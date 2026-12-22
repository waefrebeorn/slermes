/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *w23_client_785ca6_diagnostic_key(const json_t *d, size_t *len);
static void run_one(const char *arg) {
    WCUP_BEGIN("w23_diag_key");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *d = fx ? json_obj_get(fx, "d") : NULL;
    size_t klen = 0;
    char *key = w23_client_785ca6_diagnostic_key(d, &klen);
    char out[4096];
    size_t pos = 0;
    if (key) {
        for (size_t i = 0; i < klen && pos + 3 < sizeof(out); i++) {
            if (key[i] == '\0') { out[pos++] = 92; out[pos++] = '0'; }
            else out[pos++] = key[i];
        }
    }
    out[pos] = '\0';
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("w23_diag_key");
    free(key);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
