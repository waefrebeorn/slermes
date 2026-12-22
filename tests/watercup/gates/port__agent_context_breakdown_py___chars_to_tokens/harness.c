/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern long cb_chars_to_tokens_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("cb_chars_to_tokens_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    long r = cb_chars_to_tokens_json(fx);
    char out[64];
    snprintf(out, sizeof(out), "%ld", r);
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cb_chars_to_tokens_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
