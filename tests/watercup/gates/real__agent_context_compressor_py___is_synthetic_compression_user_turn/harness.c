/* gate: predicate fn over a message object fixture.
 * SYNTH_LABEL baked per gate. Fixture = message dict. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

#ifndef SYNTH_FN
#define SYNTH_FN cc_is_synthetic_compression_user_turn
#endif
#ifndef SYNTH_LABEL
#define SYNTH_LABEL "cc_is_synthetic_compression_user_turn"
#endif

extern int SYNTH_FN(const json_t *message);

static void run_one(const char *arg) {
    WCUP_BEGIN(SYNTH_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    int r = SYNTH_FN(fx);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(SYNTH_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
