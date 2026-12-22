/* gate: agent_error_classifier_py__is_auth (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int ec_is_auth(const char *reason);

static void run_one(const char *arg) {
    WCUP_BEGIN("ec_is_auth");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *rv = fx ? json_obj_get(fx, "reason") : NULL;
    const char *reason = (rv && rv->type == JSON_STRING) ? rv->str_val : NULL;
    int r = ec_is_auth(reason);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ec_is_auth");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
