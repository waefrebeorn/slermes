/* gate: wired cc_micro_find_turn_pair_end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

extern long cc_micro_find_turn_pair_end(json_t *messages, long user_idx);

static long fx_long(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long)v->num_val : 0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_micro_find_turn_pair_end");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    long r = cc_micro_find_turn_pair_end(msgs, fx_long(fx, "user_idx"));
    char buf[32];
    snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_micro_find_turn_pair_end");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
