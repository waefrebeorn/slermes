/* gate: preflight token trio (FN baked per gate). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

#ifndef PF_KIND
#define PF_KIND 1
#endif
#ifndef PF_LABEL
#define PF_LABEL "cc_rollback_interrupted_preflight_display_tokens"
#endif

extern long cc_snapshot_preflight_display_tokens(const json_t *state);
extern void cc_rollback_interrupted_preflight_display_tokens(json_t *state, long snapshot);
extern void cc_maybe_seed_preflight_display_tokens(json_t *state, long preflight_tokens);
extern void cc_state_set_num(json_t *state, const char *key, double val);
extern double cc_state_num(const json_t *state, const char *key, double def);

static void run_one(const char *arg) {
    WCUP_BEGIN(PF_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const json_t *lv = fx ? json_obj_get(fx, "last_prompt_tokens") : NULL;
    cc_state_set_num(state, "last_prompt_tokens",
                     (lv && lv->type == JSON_NUMBER) ? lv->num_val : 0.0);
    const json_t *av = fx ? json_obj_get(fx, "awaiting") : NULL;
    json_set(state, "awaiting_real_usage_after_compression",
             json_bool(av && av->type == JSON_BOOL && av->bool_val));
    const json_t *nv = fx ? json_obj_get(fx, "value") : NULL;
    long value = (nv && nv->type == JSON_NUMBER) ? (long)nv->num_val : 0;
    long result;
#if PF_KIND == 0
    result = cc_snapshot_preflight_display_tokens(state);
#else
    if (PF_KIND == 1)
        cc_rollback_interrupted_preflight_display_tokens(state, value);
    else
        cc_maybe_seed_preflight_display_tokens(state, value);
    result = cc_snapshot_preflight_display_tokens(state);
#endif
    char buf[32];
    snprintf(buf, sizeof(buf), "%ld", result);
    WCUP_VALSTR(buf);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(PF_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
