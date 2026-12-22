/* gate: agent_context_compressor_py____init__ (wired)
 * Calls cc_init_compressor_state; renders projected ctor state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern void cc_init_compressor_state(json_t *state, const json_t *args);
extern double cc_state_num(const json_t *state, const char *key, double def);

static void fmt_num(const json_t *state, const char *key, char *buf, size_t bufsz) {
    const json_t *v = json_obj_get(state, key);
    if (!v || v->type == JSON_NULL) snprintf(buf, bufsz, "null");
    else if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(buf, bufsz, "%lld", (long long)d);
        else snprintf(buf, bufsz, "%.15g", d);
    } else if (v->type == JSON_STRING) snprintf(buf, bufsz, "%s", v->str_val);
    else snprintf(buf, bufsz, "?");
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_init_compressor_state");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    cc_init_compressor_state(state, fx);
    char b1[64], b2[64], b3[64], b4[64], b5[64], b6[64], b7[64], b8[64];
    fmt_num(state, "threshold_percent", b1, sizeof(b1));
    fmt_num(state, "threshold_tokens_cap", b2, sizeof(b2));
    fmt_num(state, "proactive_prune_min_result_chars", b3, sizeof(b3));
    fmt_num(state, "summary_target_ratio", b4, sizeof(b4));
    fmt_num(state, "max_tokens", b5, sizeof(b5));
    fmt_num(state, "protect_first_n", b6, sizeof(b6));
    fmt_num(state, "proactive_prune_tokens", b7, sizeof(b7));
    fmt_num(state, "proactive_prune_min_reclaim_tokens", b8, sizeof(b8));
    const json_t *tm = json_obj_get(state, "tail_mode");
    const json_t *sm = json_obj_get(state, "summary_model");
    const json_t *qv = json_obj_get(state, "_log_init_summary");
    const json_t *prev = json_obj_get(state, "_previous_summary");
    char pack[1024];
    snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%.0f|%s|%.0f|%s",
             (json_obj_get(state, "model") && json_obj_get(state, "model")->type == JSON_STRING)
                 ? json_obj_get(state, "model")->str_val : "",
             (tm && tm->type == JSON_STRING) ? tm->str_val : "",
             b1, b2, b6, b7, b3, b8, b4, b5,
             cc_state_num(state, "compression_count", -1),
             (qv && qv->type == JSON_BOOL && qv->bool_val) ? "true" : "false",
             cc_state_num(state, "_micro_compact_cursor", -1),
             (prev && prev->type == JSON_NULL) ? "null" : "set");
    (void)sm;
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_init_compressor_state");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
