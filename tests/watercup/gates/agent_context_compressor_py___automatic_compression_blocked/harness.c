/* gate: agent_context_compressor_py___automatic_compression_blocked
 * Wired harness (was a traced copy calling the tab-packed
 * ctxc_u_* fragment). Calls cc_flow_automatic_compression_blocked
 * with a scripted io seam: refresh calls mutate io->state per
 * fixture (refresh_cooldown_in / refresh_ineffective), all
 * other seams return null. Renders blocked|deadlinecat|count. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "hermes_json.h"

extern int cc_flow_automatic_compression_blocked(void *io, json_t *state,
                                                 double now, double wall,
                                                 int ignore_cooldown);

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
    WCUP_BEGIN("cc_flow_automatic_compression_blocked");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    g_now = now;
    double wall = (double)time(NULL);
    json_t *state = json_object();
    int pres = 0;
    double v = fx_num(fx, "cooldown_in", &pres);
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
    const json_t *ic = fx ? json_obj_get(fx, "ignore_cooldown") : NULL;
    int ignore = (ic && ic->type == JSON_BOOL && ic->bool_val) ? 1 : 0;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = refresh_call;
    io.state = state;
    int blocked = cc_flow_automatic_compression_blocked((void *)&io, state, now, wall, ignore);
    const json_t *dlv = json_obj_get(state, "_anti_thrash_recovery_deadline");
    double dl = (dlv && dlv->type == JSON_NUMBER) ? json_number_value(dlv) : 0.0;
    const char *cat = "past";
    if (dl == 0.0) cat = "0";
    else if (dl > wall) cat = "armed";
    long cnt = 0;
    const json_t *cv = json_obj_get(state, "_ineffective_compression_count");
    if (cv && cv->type == JSON_NUMBER) cnt = (long)json_number_value(cv);
    char pack[128];
    snprintf(pack, sizeof(pack), "%s|%s|%ld", blocked ? "true" : "false", cat, cnt);
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_automatic_compression_blocked");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_flow_automatic_compression_blocked <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
