/* gate: rate_limit_tracker (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool rt_has_data_json(const json_t *state);
static void run_one(const char *arg) {
    WCUP_BEGIN("rt_has_data_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    bool r = rt_has_data_json(fx ? json_obj_get(fx, "state") : NULL);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("rt_has_data_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
