/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern long long ap40_get_denial_breaker_threshold_json(const json_t *fx);
static void run_one(const char *arg) {
    WCUP_BEGIN("ap40_get_denial_breaker_threshold_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    long long r = ap40_get_denial_breaker_threshold_json(fx);
    char valbuf[32];
    snprintf(valbuf, sizeof(valbuf), "%lld", r);
    WCUP_VALSTR(valbuf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ap40_get_denial_breaker_threshold_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
