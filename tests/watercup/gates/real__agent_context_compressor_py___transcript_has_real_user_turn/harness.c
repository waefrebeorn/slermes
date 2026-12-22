/* gate: real__agent_context_compressor_py___transcript_has_real_user_turn (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_transcript_has_real_user_turn(const json_t *messages);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_transcript_has_real_user_turn");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    int r = cc_transcript_has_real_user_turn(msgs);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_transcript_has_real_user_turn");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
