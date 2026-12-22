/* gate: agent_credential_pool_py___is_manual_source (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool cp_is_manual_source(const char *source);

static void run_one(const char *arg) {
    WCUP_BEGIN("cp_is_manual_source");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *sv = fx ? json_obj_get(fx, "source") : NULL;
    const char *source = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
    bool r = cp_is_manual_source(source);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cp_is_manual_source");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
