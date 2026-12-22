/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool xai_oauth_state_has_usable_tokens(const json_t *v);
static void run_one(const char *arg) {
    WCUP_BEGIN("xai_oauth_state_has_usable_tokens");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *v = fx ? json_obj_get(fx, "state") : NULL;
    bool r = xai_oauth_state_has_usable_tokens(v);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("xai_oauth_state_has_usable_tokens");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
