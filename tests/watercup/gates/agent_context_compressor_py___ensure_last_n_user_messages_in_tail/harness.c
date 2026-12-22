/* gate: wired cc_ensure_last_n_user_messages_in_tail */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern long cc_ensure_last_n_user_messages_in_tail(const json_t *messages, long cut_idx, long head_end, long n);

static long fx_long(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long)v->num_val : 0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_ensure_last_n_user_messages_in_tail");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    long r = cc_ensure_last_n_user_messages_in_tail(msgs, fx_long(fx, "cut_idx"), fx_long(fx, "head_end"), fx_long(fx, "n"));
    char buf[32];
    snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_ensure_last_n_user_messages_in_tail");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
