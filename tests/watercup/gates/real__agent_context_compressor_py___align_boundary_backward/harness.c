/* gate: align wrapper (FN baked per gate). Fixture
 * {"messages": [...], "idx": n} -> long result. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

#ifndef ALIGN_FN
#define ALIGN_FN cc_micro_align_boundary_backward
#endif
#ifndef ALIGN_LABEL
#define ALIGN_LABEL "cc_micro_align_boundary_backward"
#endif

extern long ALIGN_FN(json_t *messages, long idx);

static void run_one(const char *arg) {
    WCUP_BEGIN(ALIGN_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    const json_t *iv = fx ? json_obj_get(fx, "idx") : NULL;
    long idx = (iv && iv->type == JSON_NUMBER) ? (long)iv->num_val : 0;
    long r = ALIGN_FN(msgs, idx);
    char buf[32];
    snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(ALIGN_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
