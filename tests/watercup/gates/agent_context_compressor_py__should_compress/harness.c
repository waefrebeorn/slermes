/* gate: agent_context_compressor_py__should_compress
 * Wired harness (was a traced copy calling the fake
 * cc_should_compress with hardcoded 102400 threshold).
 * Calls cc_flow_should_compress_info; renders
 * "<should>|<reason|null>" — the [0] bool is
 * should_compress's return, reason measured alongside. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"

extern json_t *cc_flow_should_compress_info(void *io, const json_t *state,
                                            int has_prompt_tokens,
                                            long prompt_tokens,
                                            double now, double wall);

typedef struct {
    json_t *(*call)(void *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} io_shim_t;

static double g_now;
static int g_has_refresh_cd;
static double g_refresh_cd_in;
static int g_has_refresh_ineff;
static double g_refresh_ineff;

static json_t *refresh_call(void *io_, const char *name, json_t *args) {
    io_shim_t *io = (io_shim_t *)io_;
    extern void cc_state_set_num(json_t *state, const char *key, double val);
    (void)args;
    if (strcmp(name, "get_active_compression_failure_cooldown") == 0) {
        cc_state_set_num(io->state, "_summary_failure_cooldown_until",
                         g_has_refresh_cd ? g_now + g_refresh_cd_in : 0.0);
    } else if (strcmp(name, "_load_ineffective_compression_count") == 0) {
        cc_state_set_num(io->state, "_ineffective_compression_count",
                         g_has_refresh_ineff ? g_refresh_ineff : 0.0);
    }
    return json_null();
}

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
    WCUP_BEGIN("cc_flow_should_compress_info");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    g_now = now;
    double wall = (double)time(NULL);
    json_t *state = json_object();
    int pres = 0;
    double v = fx_num(fx, "threshold_tokens", &pres);
    json_set(state, "threshold_tokens", json_number(pres ? v : 0.0));
    v = fx_num(fx, "last_prompt_tokens", &pres);
    json_set(state, "last_prompt_tokens", json_number(pres ? v : 0.0));
    v = fx_num(fx, "cooldown_in", &pres);
    json_set(state, "_summary_failure_cooldown_until", json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "structural_in", &pres);
    json_set(state, "_structural_no_op_backoff_until", json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "ineffective", &pres);
    json_set(state, "_ineffective_compression_count", json_number(v));
    v = fx_num(fx, "deadline_in", &pres);
    json_set(state, "_anti_thrash_recovery_deadline", json_number(pres ? wall + v : 0.0));
    json_set(state, "quiet_mode", json_bool(true));
    g_refresh_cd_in = fx_num(fx, "refresh_cooldown_in", &g_has_refresh_cd);
    g_refresh_ineff = fx_num(fx, "refresh_ineffective", &g_has_refresh_ineff);
    double pt = fx_num(fx, "prompt_tokens", &pres);
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = refresh_call;
    io.state = state;
    json_t *r = cc_flow_should_compress_info((void *)&io, state, pres, (long)pt, now, wall);
    const json_t *sv = r ? json_obj_get(r, "should") : NULL;
    const json_t *rv = r ? json_obj_get(r, "reason") : NULL;
    const char *reason = (rv && rv->type == JSON_STRING) ? rv->str_val : "null";
    char pack[256];
    snprintf(pack, sizeof(pack), "%s|%s",
             (sv && sv->type == JSON_BOOL && sv->bool_val) ? "true" : "false", reason);
    WCUP_VALSTR(pack);
    if (r) json_free(r);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_should_compress_info");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_flow_should_compress_info <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
