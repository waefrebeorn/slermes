/* gate: agent_context_compressor_py___compression_block_reason
 * Wired harness (was a traced copy calling the tab-packed
 * ctxc_u_* fragment). Calls the faithful flow port
 * cc_flow_compression_block_reason(state, now, ignore).
 * Fixture {"cooldown_in","structural_in","ineffective",
 * "ignore_cooldown"}: *_in are seconds-from-now offsets
 * (absent -> 0.0 deadline). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "hermes_json.h"

extern json_t *cc_flow_compression_block_reason(const json_t *state,
                                                double now,
                                                int ignore_cooldown);

static double mono_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static double fx_num(const json_t *fx, const char *key, int *present) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    *present = (v && v->type == JSON_NUMBER);
    return *present ? json_number_value(v) : 0.0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_compression_block_reason");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    json_t *state = json_object();
    int pres = 0;
    double v = fx_num(fx, "cooldown_in", &pres);
    json_set(state, "_summary_failure_cooldown_until",
             json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "structural_in", &pres);
    json_set(state, "_structural_no_op_backoff_until",
             json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "ineffective", &pres);
    json_set(state, "_ineffective_compression_count", json_number(v));
    const json_t *ic = fx ? json_obj_get(fx, "ignore_cooldown") : NULL;
    int ignore = (ic && ic->type == JSON_BOOL && ic->bool_val) ? 1 : 0;
    json_t *r = cc_flow_compression_block_reason(state, now, ignore);
    const char *s = (r && r->type == JSON_STRING) ? r->str_val : "";
    WCUP_VALSTR(s);
    if (r) json_free(r);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_compression_block_reason");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_flow_compression_block_reason <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
