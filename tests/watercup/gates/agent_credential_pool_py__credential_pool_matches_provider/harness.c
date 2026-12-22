/* gate: agent_credential_pool_py__credential_pool_matches_provider (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool cp_pool_matches_provider(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("cp_pool_matches_provider");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    bool r = cp_pool_matches_provider(fx);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cp_pool_matches_provider");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
