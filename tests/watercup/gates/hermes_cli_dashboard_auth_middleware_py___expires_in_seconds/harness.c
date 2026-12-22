/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern long da_access_token_max_age(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("da_access_token_max_age");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    long r = da_access_token_max_age(fx);
    char buf[64];
    snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("da_access_token_max_age");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
