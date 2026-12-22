/* gate: wired — ac_format_exhausted_json */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *ac_format_exhausted_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("ac_format_exhausted_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = ac_format_exhausted_json(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ac_format_exhausted_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
